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

    while (true) {
        // ==========================================
        // STEP 2: CAPTURE
        // ==========================================
        // Read a new frame from the camera into the 'frame' variable.

        cap >> frame;
        
        // Safety check: if the frame is empty (camera disconnected), break the loop.
        if (frame.empty()) break;

        // ==========================================
        // STEP 3: PROCESSING
        // ==========================================
        // Convert the 'frame' (BGR) to 'gray' (Grayscale).
        // Code constant: cv::COLOR_BGR2GRAY

        cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

        // Calculate the average brightness of the 'gray' image.
        cv::Scalar avgBrightness = cv::mean(gray);

        // ==========================================
        // STEP 4: OUTPUT
        // ==========================================
        // Print the brightness value to the console.

        //std::cout << avgBrightness.val[0] << "\r";

        if (avgBrightness.val[0] <= 120){
            std::cout << "0" << "\r";
        }
        else{
            std::cout << "1" << "\r";
        }
        
        // Display the live camera feed in a window.

        cv::imshow("Window Name", frame);

        // ==========================================
        // STEP 5: USER INPUT
        // ==========================================
        // Wait for 1 millisecond and check if the user pressed 'ESC'.
        // If the key is 27, break the loop.
        if (cv::waitKey(1) == 27){
            break;
        }
    }

    return 0;
}