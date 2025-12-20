#include <opencv2/highgui.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <opencv2/videoio.hpp>

int main() {
    // ==========================================
    // STEP 1: INITIALIZATION
    // ==========================================
    cv::VideoCapture cap(0);
    if (!cap.isOpened()) {
        std::cerr << "Error: Camera failed." << std::endl;
        return -1;
    }

    std::cout << "Receiver Ready. Waiting for Data (Start Bit)..." << std::endl;

    cv::Mat frame, gray;

    // CONSTANTS
    const int BIT_DURATION_MS = 500; 
    const double THRESHOLD = 170.0; 

    // ==========================================
    // OUTER LOOP: PROCESS MULTIPLE CHARACTERS
    // ==========================================
    // This loop allows us to receive one letter, print it, and immediately 
    // go back to waiting for the next one.
    while (true) {  
        // --- STATE 1: IDLE (Wait for STABLE Rising Edge) ---
        bool startDetected = false;
        while (!startDetected) {
            cap >> frame;
            if (frame.empty()) break;

            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            double level = cv::mean(gray).val[0];
            cv::imshow("Receiver View", frame);

            // 1. Initial Detection
            if (level > THRESHOLD) {
                // Potential signal detected. Now we stress-test it.
                std::cout << "Signal detected... Verifying..." << std::endl;
                
                bool isReal = true;
                
                // 2. STABILITY CHECK LOOP
                // Check 4 more times, waiting 50ms between each check.
                // Total verification time = 200ms.
                for(int k=0; k<4; k++) {
                    cv::waitKey(50); // Wait 50ms
                    
                    cap >> frame;
                    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
                    double checkLevel = cv::mean(gray).val[0];
                    
                    // If it drops below threshold, it was just movement/noise.
                    if (checkLevel <= THRESHOLD) {
                        isReal = false;
                        std::cout << "Fake signal (Noise) - Resetting." << std::endl;
                        break; 
                    }
                }

                // 3. If it survived the stress test, accept it.
                if (isReal) {
                    startDetected = true;
                    std::cout << "Start Bit Confirmed!" << std::endl;
                }
            } 
            else {
                // If black, allow exit
                if (cv::waitKey(1) == 27) return 0;
            }
        }
        
        if (frame.empty()) break; 

        // --- STATE 2: ALIGNMENT ---
        // We verified for 200ms. 
        // We want to be at 250ms (Center of Start Bit).
        // So we only wait the remaining 50ms.
        cv::waitKey(50); 
        
        // Now jump to the center of Data Bit 0
        cv::waitKey(BIT_DURATION_MS);

        // --- STATE 3: READ 8 DATA BITS ---
        unsigned char receivedChar = 0; // This variable will hold our byte

        for (int i = 0; i < 8; i++) {
            // A. Capture & Measure
            cap >> frame;
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            double level = cv::mean(gray).val[0];
            
            // B. Decode Bit
            int bit = (level > THRESHOLD) ? 1 : 0;
            
            // C. Build the Byte
            // Update 'receivedChar' by shifting it left and adding the new bit.
            receivedChar = (receivedChar << 1) | bit;
            
            // Visual Debug
            std::cout << bit << std::flush;
            cv::imshow("Receiver View", frame);
            
            // D. Wait for next bit
            // TODO: Sleep for BIT_DURATION_MS
            cv::waitKey(BIT_DURATION_MS);
        }

        // --- STATE 4: PRINT CHARACTER ---
        // We cast the unsigned char to a standard char to print the letter (e.g., 'A')
        std::cout << " -> '" << (char)receivedChar << "'" << std::endl;


        // --- STATE 5: COOLDOWN (Stop Bit) ---
        // The sender transmits a '0' (Black) at the end to reset the line.
        // Wait for BIT_DURATION_MS so we don't accidentally read the Stop Bit as data.
        cv::waitKey(BIT_DURATION_MS);
    }

    return 0;
}