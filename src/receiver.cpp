#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <opencv2/videoio.hpp>
#include <ostream>

int main() {
    // ==========================================
    // STEP 1: INITIALIZATION
    // ==========================================
    // Create a cv::VideoCapture object to access the webcam.
    cv::VideoCapture cap(0);
    
    // Check if the camera opened successfully.
    if (cap.isOpened()){
        std::cout << "capture is opened" << std::endl;
    }
    else{
        std::cout << "Error, the camera did not open successfully" << std::endl;
        return -1;
    }

    std::cout << "Receiver started. Press 'ESC' to exit." << std::endl;

    // Variables to hold the image data
    cv::Mat frame; // The raw color frame from the camera
    cv::Mat gray;  // The frame converted to grayscale

    // Define timing constants
    const int BIT_DURATION_MS = 500; // 500ms
    const double THRESHOLD = 120.0;

    // ==========================================
    // STEP 2: SYNCHRONIZATION (WAIT FOR '1')
    // ==========================================
    // We stay in this loop until we see the first flash of light.
    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        cv::Scalar avgBrightness = cv::mean(gray);
        double level = avgBrightness.val[0];

        // Visual aid so you can aim the camera
        cv::imshow("Receiver View", frame);

        // TODO: Check for the "Start Bit" (Rising Edge)
        // If 'level' is greater than THRESHOLD, we have detected the start of transmission.
        // Break this loop immediately.
        
        // ... if (level > THRESHOLD) break; ...
        if (level > THRESHOLD){
            break;
        }

        // Allow exit while waiting
        if (cv::waitKey(1) == 27) return 0;
    }

    std::cout << "\nSYNC DETECTED! Aligning to center of bit..." << std::endl;

    // ==========================================
    // STEP 3: ALIGNMENT
    // ==========================================
    // We just detected the edge (Time = 0). We want to sample in the MIDDLE of the bit.
    // TODO: Wait for half the bit duration.
    // Hint: cv::waitKey(BIT_DURATION_MS / 2);
    cv::waitKey(BIT_DURATION_MS / 2);


    // ==========================================
    // STEP 4: SAMPLING LOOP (THE METRONOME)
    // ==========================================
    // Now we enter the main loop, but we read slowly (once per bit).
    while (true) {
        // 1. Capture
        cap >> frame;
        if (frame.empty()) break;

        // 2. Process
        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        cv::Scalar avgBrightness = cv::mean(gray);
        double level = avgBrightness.val[0];

        // 3. Output Logic
        // We use 'std::flush' to force the text to appear immediately without a newline
        if (level <= THRESHOLD){
            std::cout << "0" << std::flush;
        }
        else{
            std::cout << "1" << std::flush;
        }
        
        // Display for debugging
        cv::imshow("Receiver View", frame);

        // 4. TIMING (CRITICAL CHANGE)
        // Instead of waitKey(1), we wait for the full bit duration.
        // This keeps us synchronized with the sender.
        // TODO: Wait for BIT_DURATION_MS.
        
        // if (cv::waitKey(...) == 27) break;

        if (cv::waitKey(BIT_DURATION_MS) == 27){
            break;
        }
    }

    return 0;
}