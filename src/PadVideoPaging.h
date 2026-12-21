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

// In 7.4.9 outer feeds, listRoot.bounds already subtracts the 60pt tab reserve
// (820x1120 portrait, 1180x760 landscape) inside full window bounds (820x1180 /
// 1180x820). Resolve against windowHeight when listRoot matches windowWidth so
// HGAPadPageHeight never subtracts the 60pt reserve a second time.
static inline double HGAPadResolvedPageHeight(double rootWidth, double rootHeight,
                                              double windowWidth, double windowHeight,
                                              double oldPageHeight) {
    int useWinHeight = windowWidth >= 600.0 && windowHeight >= 500.0 &&
        fabs(windowWidth - rootWidth) <= 2.0 &&
        windowHeight - rootHeight >= -2.0 && windowHeight - rootHeight <= 120.0;
    double refHeight = useWinHeight ? windowHeight : rootHeight;
    double resolved = HGAPadPageHeight(rootWidth, refHeight, oldPageHeight);
    return useWinHeight ? fmin(rootHeight, resolved) : resolved;
}

static inline int HGAPadRootViewportMatchesWindow(double rootWidth, double rootHeight,
                                                  double windowWidth, double windowHeight) {
    if (rootWidth < 600.0 || rootHeight < 500.0 || fabs(rootWidth - rootHeight) <= 2.0) return 0;
    if (windowWidth >= 600.0 && windowHeight >= 500.0 && fabs(windowWidth - windowHeight) > 2.0) {
        if ((rootWidth > rootHeight) != (windowWidth > windowHeight)) return 0;
        if (fabs(rootWidth - windowWidth) > 2.0) return 0;
        if (windowHeight - rootHeight < -2.0 || windowHeight - rootHeight > 160.0) return 0;
    }
    return 1;
}

static inline double HGAPadResolveHorizontalPageOriginX(double curOriginX, double curWidth,
                                                        double targetWidth, long long authoritativeIndex) {
    if (targetWidth < 600.0) return -1.0;
    if (authoritativeIndex >= 0) return (double)authoritativeIndex * targetWidth;
    if (fabs(curOriginX) < 1.0) return 0.0;
    if (curWidth < 600.0) return -1.0;
    if (fabs(curWidth - targetWidth) <= 2.0) {
        if (fabs(remainder(curOriginX, targetWidth)) <= 2.0)
            return fmax(0.0, round(curOriginX / targetWidth)) * targetWidth;
        return curOriginX;
    }
    if (fabs(remainder(curOriginX, curWidth)) <= 2.0)
        return fmax(0.0, round(curOriginX / curWidth)) * targetWidth;
    if (fabs(remainder(curOriginX, targetWidth)) <= 2.0)
        return fmax(0.0, round(curOriginX / targetWidth)) * targetWidth;
    return -1.0;
}

static inline double HGAPadRestingOffset(double offset, double oldHeight, double newHeight, long long playingPage) {
    // At some indices both strides land on the same coordinate. Use the
    // host's playing section to distinguish a restored offset from an old one.
    if (fabs(remainder(offset,newHeight))<=1 &&
        (fabs(remainder(offset,oldHeight))>1 || playingPage==llround(offset/newHeight))) return offset;
    return fmax(0, round(offset / oldHeight)) * newHeight;
}
