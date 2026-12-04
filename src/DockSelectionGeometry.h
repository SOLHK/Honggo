#ifndef HG_DOCK_SELECTION_GEOMETRY_H
#define HG_DOCK_SELECTION_GEOMETRY_H

#include <math.h>
#include <stdbool.h>

typedef struct {
    double x, y, width, height;
} HGADockSelectionBounds;

static const double HGADockMinimumWidthRatio = 0.55;

static inline double HGADockRowWidth(double available,double ratio,double accessory,
                                      unsigned visible,unsigned fullCount,bool stockWidth) {
    const double requested=fmin(available-8,ratio*available);
    // At the stock setting, hiding a tab removes its slot. The remaining
    // glyphs retain the spacing of the complete bar.
    const double slots=stockWidth ? (requested-accessory)*visible/fullCount : requested-accessory;
    return fmin(available-8,accessory+fmax(44*visible,slots));
}

static inline double HGADockConfiguredRowWidth(double width,double windowHeight,double ratio,double accessory,
                                                unsigned visible,unsigned fullCount,double defaultRatio) {
    bool stock=fabs(ratio-defaultRatio)<0.00001;
    if (fmin(width,windowHeight)<600 || ratio>=defaultRatio || stock)
        return HGADockRowWidth(width,ratio,accessory,visible,fullCount,stock);
    // The reference three-item iPad capsule is 282pt wide in either orientation.
    double standard=HGADockRowWidth(width,defaultRatio,accessory,visible,fullCount,true);
    double compact=fmin(standard,accessory+94.0*visible);
    double progress=fmax(0,(ratio-HGADockMinimumWidthRatio)/(defaultRatio-HGADockMinimumWidthRatio));
    return compact+(standard-compact)*progress;
}

// The captured UIKit item platter is 62pt high, with 4pt above and below its resting lens.
static inline double HGADockRestingInset(double height) { return height * (4.0 / 62.0); }

static inline HGADockSelectionBounds HGADockSelectionBoundsForState(
        double center,double capsuleWidth,double capsuleHeight,double slotWidth,bool pressed) {
    const double restingInset=HGADockRestingInset(capsuleHeight);
    const double inset=pressed ? 0 : restingInset;
    const double restingWidth=slotWidth+fmin(2*restingInset,slotWidth*0.075);
    // Keep the lifted thumb taut around the capsule rim with a subtle liquid
    // bridge between adjacent tab centers, avoiding fish-eye over-expansion.
    const double distance=pressed ? fabs(remainder(center-slotWidth*0.5,slotWidth))/(slotWidth*0.5) : 0;
    const double stretch=distance*distance*(3-2*distance);
    const double width=fmin(pressed ? restingWidth+slotWidth*(0.024+0.076*stretch) : restingWidth,capsuleWidth-2*inset);
    const double height=pressed ? capsuleHeight*(1.036-0.022*stretch) : capsuleHeight-2*inset;
    // Slide the lifted lens inward at the ends, retaining its full width.
    const double left=fmax(inset,fmin(center-width*0.5,capsuleWidth-inset-width));
    return (HGADockSelectionBounds){left,(capsuleHeight-height)*0.5,width,height};
}

#endif
