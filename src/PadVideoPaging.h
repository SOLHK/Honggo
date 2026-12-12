#pragma once
#include <math.h>

// The home feed reserves space for the dock. Episode detail uses the full
// height. UIKit may already have updated the width while retaining either
// viewport height from the previous orientation.
static inline double HGAPadPageHeight(double width, double height, double pageHeight) {
    double reserve = width - pageHeight;
    if (height - pageHeight >= -2 && height - pageHeight <= 120) return pageHeight;
    if (reserve >= -2 && reserve <= 120) return height - fmax(0, reserve);
    return pageHeight;
}

// The channel container and the video page can reserve different amounts
// (54 and 60 points on the 820 x 1180 iPad). Both are relative to the window.
static inline double HGAPadFeedPageHeight(double width, double height, double containerHeight, double pageHeight) {
    return fmin(containerHeight, HGAPadPageHeight(width, height, pageHeight));
}

static inline int HGAPadMatchesPreviousSlot(double x, double oldWidth, double newWidth, long long index) {
    return index > 0 && fabs(x - index * oldWidth) <= 2 && fabs(x - index * newWidth) > 2;
}

static inline double HGAPadRestingOffset(double offset, double oldHeight, double newHeight, long long playingPage) {
    // At some indices both strides land on the same coordinate. Use the
    // host's playing section to distinguish a restored offset from an old one.
    if (fabs(remainder(offset,newHeight))<=1 &&
        (fabs(remainder(offset,oldHeight))>1 || playingPage==llround(offset/newHeight))) return offset;
    return fmax(0, round(offset / oldHeight)) * newHeight;
}
