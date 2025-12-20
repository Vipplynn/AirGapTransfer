#include <opencv2/core/fast_math.hpp>
#include <opencv2/core/hal/interface.h>
#include <opencv2/core/types.hpp>
#include <opencv2/core/utility.hpp>
#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    // ==========================================
    // SETTINGS
    // ==========================================
    int fps = 30;             // Frames per second for the display loop
    int msPerFrame = 1000 / fps;
    
    // Define the duration of one bit in milliseconds. 
    // Start with 500ms (2 bits per second).
    int bitDurationMs = 500; 

    // ==========================================
    // SETUP
    // ==========================================
    // Create a black image (Mat) to act as the screen.
    cv::Mat blackImg = cv::Mat::zeros(400, 400, CV_8UC1);
    
    // Create a white image.
    cv::Mat whiteImg(400,400, CV_8UC1,cv::Scalar(255));
    
    std::string windowName = "Sender Screen";
    cv::namedWindow(windowName);

    std::cout << "Sender started. Press 'ESC' to exit." << std::endl;
    std::cout << "Transmitting at " << bitDurationMs << "ms per bit." << std::endl;

    // Timing variables
    // OpenCV doesn't have a simple "timer", so we check the system clock.
    double lastToggleTime = (double)cv::getTickCount();
    bool isWhite = false;

    while (true) {
        // ==========================================
        // LOGIC: THE METRONOME
        // ==========================================
        // 1. Get current time
        double currentTime = (double)cv::getTickCount();
        
        // 2. Calculate time passed in milliseconds
        double timePassed = (currentTime - lastToggleTime) / cv::getTickFrequency() * 1000.0;
        if (timePassed > bitDurationMs){
            isWhite = !isWhite;
            lastToggleTime = currentTime;
        }
        
        // ==========================================
        // DISPLAY
        // ==========================================
        // Show either the White or Black image based on 'isWhite'.
        cv::imshow(windowName, isWhite ? whiteImg : blackImg);
        // ==========================================
        // INPUT
        // ==========================================
        if (cv::waitKey(msPerFrame) == 27) break;
    }

    return 0;
}