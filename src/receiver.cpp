#define NOMINMAX // Stop windows from redefining min() and max()
#include <windows.h>
#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <utilapiset.h>
#include <vector>
#include <algorithm>

using namespace cv;
using namespace std;

// HELPERS
bool comparePoints(Point a, Point b) { return a.y < b.y; }
bool compareContourAreas(const vector<Point>& a, const vector<Point>& b) { return contourArea(a) > contourArea(b); }
bool isInside(Point p, int width, int height) { return (p.x >= 0 && p.x < width && p.y >= 0 && p.y < height); }
uint8_t calculateCRC8(const string& data) {
    uint8_t crc = 0;
    for (char c : data) {
        crc ^= (uint8_t)c;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) crc = (crc << 1) ^ 0x07;
            else crc <<= 1;
        }
    }
    return crc;
}

// TUNING VARIABLES
int THRESH_VAL = 180;
int SAMPLE_SIZE = 14;
int CLOCK_THRESHOLD = 128;

int main() {
    cout << "=== AUTO-TRACKING OPTICAL RECEIVER ===" << endl;
    cout << "Point camera at sender, adjust Threshold slider until anchors lock" << endl;
    cout << "Press 'R' to reset | W/S to adjust grid | ESC to quit" << endl;
    
    VideoCapture cap(0);
    if (!cap.isOpened()) return -1;

    namedWindow("Controls", WINDOW_AUTOSIZE);
    createTrackbar("Threshold", "Controls", &THRESH_VAL, 255);
    createTrackbar("Sample Size", "Controls", &SAMPLE_SIZE, 30);
    createTrackbar("Clock Thresh", "Controls", &CLOCK_THRESHOLD, 255);

    Mat frame, gray, binary;
    
    // STATE
    int bitMap[] = {0, 1, 2, 3, 5, 6, 7, 8};
    double gridDivisor = 5.5; 
    vector<Point> frozenGrid;
    
    // CLOCK STATE
    bool clockWasLow = true;
    int charCount = 0;
    double lastReadTime = -10000.0;
    const int MIN_READ_INTERVAL = 400;

    // STATE VARIABLES
    enum State { IDLE, READING_LENGTH, READING_PAYLOAD, READING_CRC };
    State currentState = IDLE;
    int payloadLength = 0;
    string buffer = "";
    
    while (true) {
        cap >> frame;
        if (frame.empty()) continue;
        int width = frame.cols; 
        int height = frame.rows;
        double now = (double)getTickCount() / getTickFrequency() * 1000.0;

        // CONTROLS
        char key = (char)waitKey(1);
        if (key == 27) break;
        if (key == 'w' || key == 'W') gridDivisor -= 0.1; 
        if (key == 's' || key == 'S') gridDivisor += 0.1; 
        if (key == 'r' || key == 'R') {
            clockWasLow = true;
            charCount = 0;
            lastReadTime = -10000.0;
            cout << "\n[RESET]\n" << flush;
        }

        // IMAGE PROC
        cvtColor(frame, gray, COLOR_BGR2GRAY);
        threshold(gray, binary, THRESH_VAL, 255, THRESH_BINARY);

        // AUTO-TRACKING GRID DETECTION
        vector<Point> currentGrid;
        vector<vector<Point>> contours;
        findContours(binary, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
        sort(contours.begin(), contours.end(), compareContourAreas);

        vector<Point> anchors;
        int maxCheck = min((int)contours.size(), 10);
        
        for (int i = 0; i < maxCheck; i++) {
            double area = contourArea(contours[i]);
            
            if (area > 500 && area < 50000) {
                vector<Point> approx;
                approxPolyDP(contours[i], approx, 0.04 * arcLength(contours[i], true), true);
                
                if (approx.size() == 4 && isContourConvex(approx)) {
                    Moments m = moments(contours[i]);
                    if (m.m00 != 0) {
                        Point center(m.m10/m.m00, m.m01/m.m00);
                        anchors.push_back(center);
                        
                        // Draw purple dot on detected anchor
                        circle(frame, center, 5, Scalar(255,0,255), -1);
                        putText(frame, to_string((int)area), center + Point(10,10), 
                               FONT_HERSHEY_PLAIN, 0.8, Scalar(255,0,255), 1);
                    }
                }
            }
            if (anchors.size() >= 2) break;
        }

        // GRID GENERATION
        if (anchors.size() >= 2) {
            sort(anchors.begin(), anchors.end(), comparePoints);
            Point top = anchors.front(); 
            Point bot = anchors.back();
            
            // Draw tracking indicators
            line(frame, top, bot, Scalar(0, 255, 0), 2);
            circle(frame, top, 8, Scalar(0,255,0), 2);
            circle(frame, bot, 8, Scalar(0,255,0), 2);
            
            Point center = (top + bot) / 2;
            double dist = norm(bot - top);
            double step = dist / gridDivisor; 

            for(int row=-1; row<=1; row++) {
                for(int col=-1; col<=1; col++) {
                    currentGrid.push_back(Point(center.x + (col * step), center.y + (row * step)));
                }
            }
            
            frozenGrid = currentGrid;
            putText(frame, "TRACKING - " + to_string(anchors.size()) + " anchors", 
                   Point(20, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0,255,0), 2);
                   
        } else if (!frozenGrid.empty()) {
            currentGrid = frozenGrid;
            putText(frame, "USING BACKUP GRID", Point(20, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0,165,255), 2);
        } else {
            string searchMsg = "SEARCHING... (Found " + to_string(anchors.size()) + " anchors - need 2)";
            putText(frame, searchMsg, Point(20, 30), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0,0,255), 2);
            putText(frame, "Adjust Threshold slider!", Point(20, 60), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0,0,255), 2);
        }

        // DECODING
        if (!currentGrid.empty()) {
            
            // READ CLOCK
            double clockAvg = 0;
            if (isInside(currentGrid[4], width, height)) {
                Rect roi(currentGrid[4].x - SAMPLE_SIZE/2, currentGrid[4].y - SAMPLE_SIZE/2, SAMPLE_SIZE, SAMPLE_SIZE);
                roi = roi & Rect(0, 0, width, height);
                clockAvg = mean(binary(roi))[0];
            }

            bool clockIsHigh = (clockAvg > CLOCK_THRESHOLD);
            double timeSinceLastRead = (now - lastReadTime);
            bool canRead = (timeSinceLastRead >= MIN_READ_INTERVAL);
            bool risingEdge = clockWasLow && clockIsHigh && canRead;
            
            // READ ON RISING EDGE
            if (risingEdge) {
                lastReadTime = now;
                int currentByte = 0;
                
                // 1. Bit Extraction Loop (Keep this)
                for (int b = 0; b < 8; b++) {
                    int idx = bitMap[b];
                    Point p = currentGrid[idx];

                    if (isInside(p, width, height)) {
                        Rect roi(p.x - SAMPLE_SIZE/2, p.y - SAMPLE_SIZE/2, SAMPLE_SIZE, SAMPLE_SIZE);
                        roi = roi & Rect(0, 0, width, height);
                        
                        double val = mean(binary(roi))[0];
                        int bit = (val > 128) ? 1 : 0; 
                        currentByte |= (bit << b);
                        
                        if(bit) rectangle(frame, roi, Scalar(0,255,0), 2);
                    }
                }
                
                // === STATE MACHINE LOGIC ===
                cout << "[DEBUG] Rx Byte: " << currentByte << endl; 

                if (currentState == IDLE) {
                    if (currentByte == 0xAA) { // 170
                        cout << "[SYNC] Header Detected" << endl;
                        currentState = READING_LENGTH;
                    }
                } 
                else if (currentState == READING_LENGTH) {
                    payloadLength = currentByte;
                    buffer = ""; 
                    cout << "[INFO] Expecting Payload: " << payloadLength << " bytes" << endl;
                    currentState = READING_PAYLOAD;
                } 
                else if (currentState == READING_PAYLOAD) {
                    buffer += (char)currentByte;
                    if (buffer.length() == payloadLength) {
                        currentState = READING_CRC; // Move to CRC check
                    }
                }
                else if (currentState == READING_CRC) {
                    uint8_t receivedCRC = currentByte;
                    uint8_t calculatedCRC = calculateCRC8(buffer);

                    if (receivedCRC == calculatedCRC) {
                        cout << "\n[RECV] VALID PACKET: " << buffer << "\n" << endl;
                        Beep(1000, 500); // 1000Hz for 500ms
                    } else {
                        cout << "\n[ERR] CRC MISMATCH! (Recv: " << (int)receivedCRC 
                             << ", Calc: " << (int)calculatedCRC << ") - Discarding.\n" << endl;
                        // Low Pitch Beep (packet failed)
                        Beep(500, 300); // 500Hz for 300ms
                    }
                    currentState = IDLE;
                }
                // ============================
                
                clockWasLow = false;
            }
            else if (!clockIsHigh) {
                clockWasLow = true;
            }

            // VISUAL DEBUG
            for(int i=0; i<9; i++) {
                if (isInside(currentGrid[i], width, height)) {
                    Rect roi(currentGrid[i].x - SAMPLE_SIZE/2, currentGrid[i].y - SAMPLE_SIZE/2, SAMPLE_SIZE, SAMPLE_SIZE);
                    roi = roi & Rect(0, 0, width, height);
                    
                    double val = mean(binary(roi))[0];
                    Scalar color;
                    if (i == 4) {
                        color = clockIsHigh ? Scalar(0,255,255) : Scalar(128,0,128);
                        rectangle(frame, roi, color, 3);
                    } else {
                        color = (val > 128) ? Scalar(0,255,0) : Scalar(100,100,100);
                        rectangle(frame, roi, color, 1);
                    }
                }
            }
            
            // STATUS
            string clockText = "CLK:" + to_string((int)clockAvg) + (clockIsHigh ? " [HIGH]" : " [LOW]");
            putText(frame, clockText, Point(20, 90), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0,255,255), 2);
            putText(frame, "State: " + to_string(currentState), Point(20, 115), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0,255,255), 2);
        }

        imshow("Receiver", frame);
        imshow("Binary View", binary);
    }
    
    std::cout << "\n\nTotal characters: " << charCount << endl;
    return 0;
}