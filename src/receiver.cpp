#define NOMINMAX
#include <windows.h>
#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream> 

using namespace cv;
using namespace std;

// --- RELIABLE CONFIG ---
int THRESH_VAL = 180;
int SAMPLE_SIZE = 14;
int CLOCK_THRESHOLD = 128;
// -----------------------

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

int main() {
    cout << "=== RELIABLE RECEIVER (LAB 7) ===" << endl;
    Beep(1000, 200); 

    VideoCapture cap(0);
    if (!cap.isOpened()) return -1;

    namedWindow("Controls", WINDOW_AUTOSIZE);
    createTrackbar("Threshold", "Controls", &THRESH_VAL, 255);

    Mat frame, gray, binary;
    int bitMap[] = {0, 1, 2, 3, 5, 6, 7, 8};
    double gridDivisor = 5.5; 
    vector<Point> frozenGrid;
    
    // SLOW DEBOUNCE (Matches 500ms Sender)
    bool clockWasLow = true;
    double lastReadTime = -10000.0;
    const int MIN_READ_INTERVAL = 280; 

    enum State { IDLE, READING_SEQ, READING_LENGTH, READING_PAYLOAD, READING_CRC };
    State currentState = IDLE;
    
    int currentSeqNum = 0;
    int payloadLength = 0;
    string buffer = "";
    vector<char> fileData;

    while (true) {
        cap >> frame;
        if (frame.empty()) continue;
        int width = frame.cols; int height = frame.rows;
        double now = (double)getTickCount() / getTickFrequency() * 1000.0;

        char key = (char)waitKey(1);
        if (key == 27) break;
        if (key == 'r') {
            currentState = IDLE;
            fileData.clear();
            cout << "\n[RESET] Ready." << endl;
        }

        cvtColor(frame, gray, COLOR_BGR2GRAY);
        threshold(gray, binary, THRESH_VAL, 255, THRESH_BINARY);

        // --- GRID TRACKING (Simplified for length) ---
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
                if (approx.size() == 4) {
                    Moments m = moments(contours[i]);
                    if (m.m00 != 0) anchors.push_back(Point(m.m10/m.m00, m.m01/m.m00));
                }
            }
        }
        if (anchors.size() >= 2) {
            sort(anchors.begin(), anchors.end(), comparePoints);
            Point top = anchors.front(); Point bot = anchors.back();
            Point center = (top + bot) / 2;
            double step = norm(bot - top) / gridDivisor;
            for(int r=-1; r<=1; r++) for(int c=-1; c<=1; c++) 
                currentGrid.push_back(Point(center.x + (c * step), center.y + (r * step)));
            frozenGrid = currentGrid;
            line(frame, top, bot, Scalar(0,255,0), 2);
        } else if (!frozenGrid.empty()) currentGrid = frozenGrid;

        if (!currentGrid.empty()) {
            double clockAvg = 0;
            if (isInside(currentGrid[4], width, height)) {
                Rect roi(currentGrid[4].x - 7, currentGrid[4].y - 7, 14, 14);
                clockAvg = mean(binary(roi & Rect(0,0,width,height)))[0];
            }

            bool clockIsHigh = (clockAvg > CLOCK_THRESHOLD);
            bool risingEdge = clockWasLow && clockIsHigh && ((now - lastReadTime) >= MIN_READ_INTERVAL);

            if (risingEdge) {
                lastReadTime = now;
                int currentByte = 0;
                for (int b = 0; b < 8; b++) {
                    Point p = currentGrid[bitMap[b]];
                    if (isInside(p, width, height)) {
                        double val = mean(binary(Rect(p.x-7, p.y-7, 14, 14) & Rect(0,0,width,height)))[0];
                        if (val > 128) currentByte |= (1 << b);
                    }
                }

                // === STATE MACHINE ===
                cout << "[RX] Byte: " << currentByte << endl;

                switch (currentState) {
                    case IDLE:
                        if (currentByte == 0xAA) {
                            cout << "--- Header ---" << endl;
                            currentState = READING_SEQ;
                        }
                        break;
                    case READING_SEQ:
                        currentSeqNum = currentByte;
                        cout << "Seq: " << currentSeqNum << endl;
                        currentState = READING_LENGTH;
                        break;
                    case READING_LENGTH:
                        payloadLength = currentByte;
                        buffer = "";
                        cout << "Len: " << payloadLength << endl;
                        if (payloadLength == 0) {
                            cout << "=== EOF: SAVING ===" << endl;
                            ofstream outfile("output_file.bin", ios::out | ios::binary);
                            outfile.write(fileData.data(), fileData.size());
                            outfile.close();
                            cout << "SAVED!" << endl;
                            Beep(3000, 2000); 
                            fileData.clear();
                            currentState = IDLE;
                        } else currentState = READING_PAYLOAD;
                        break;
                    case READING_PAYLOAD:
                        buffer += (char)currentByte;
                        if (buffer.length() == payloadLength) currentState = READING_CRC;
                        break;
                    case READING_CRC:
                        uint8_t receivedCRC = currentByte;
                        uint8_t calcCRC = calculateCRC8(buffer);
                        if (receivedCRC == calcCRC) {
                            cout << "CRC VALID." << endl;
                            Beep(3000, 1000); // 1.0s Reliable Beep
                            for(char c : buffer) fileData.push_back(c);
                        } else {
                            cout << "CRC FAIL." << endl;
                        }
                        currentState = IDLE;
                        break;
                }
                clockWasLow = false;
            } else if (!clockIsHigh) clockWasLow = true;
        }
        imshow("Receiver", frame);
        imshow("Binary", binary);
    }
    return 0;
}