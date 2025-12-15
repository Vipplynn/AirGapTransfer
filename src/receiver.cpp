#include <opencv2/opencv.hpp>
#include <iostream>
#include <opencv2/videoio.hpp>

using std::cout;
using std::cin;

/*
cv::VideoCapture:

Usage: cv::VideoCapture cap(0);

Check: cap.isOpened() (returns bool)

Read: cap >> myImageContainer;

cv::cvtColor:

Documentation: Converts an image from one color space to another.

Syntax: cv::cvtColor(src, dst, cv::COLOR_BGR2GRAY);

Note: OpenCV uses BGR (Blue-Green-Red) by default, not RGB.

cv::mean:

Documentation: Calculates the average value of array elements.

Syntax: cv::Scalar result = cv::mean(myImage);

Accessing the number: double val = result.val[0];

cv::imshow:

Syntax: cv::imshow("Title", myImage);

cv::waitKey:

Syntax: char key = (char)cv::waitKey(delay_in_ms);

Note: imshow will NOT work unless waitKey is called immediately after it.

*/

int main() {
    // ==========================================
    // STEP 1: INITIALIZATION
    // ==========================================
    // TODO: Create a cv::VideoCapture object to access the webcam.
    // Hint: Pass 0 as the argument for the default camera.
    cv::VideoCapture cap(0);
    
    // TODO: Check if the camera opened successfully.
    // Hint: Use the .isOpened() method. If it fails, print an error and return -1.
    if (cap.isOpened()){
        cout << "capture is opened\n";
    }
    else{
        cout << "Error, the camera did not open successfully\n";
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
        // TODO: Read a new frame from the camera into the 'frame' variable.
        // Hint: You can use the stream operator: cap >> frame;
        
        // Safety check: if the frame is empty (camera disconnected), break the loop.
        if (frame.empty()) break;

        // ==========================================
        // STEP 3: PROCESSING
        // ==========================================
        // TODO: Convert the 'frame' (BGR) to 'gray' (Grayscale).
        // Hint: Use cv::cvtColor(input, output, code).
        // Code constant: cv::COLOR_BGR2GRAY

        // TODO: Calculate the average brightness of the 'gray' image.
        // Hint: Use cv::mean(image). It returns a cv::Scalar.
        // Access the first value of the scalar with .val[0].
        
        // ==========================================
        // STEP 4: OUTPUT
        // ==========================================
        // TODO: Print the brightness value to the console.
        // Hint: Use std::cout. End with "\r" instead of std::endl to keep it on one line.
        
        // TODO: Display the live camera feed in a window.
        // Hint: Use cv::imshow("Window Name", frame);

        // ==========================================
        // STEP 5: USER INPUT
        // ==========================================
        // TODO: Wait for 1 millisecond and check if the user pressed 'ESC'.
        // Hint: cv::waitKey(1) returns the key code. ESC is usually 27.
        // If the key is 27, break the loop.
    }

    return 0;
}