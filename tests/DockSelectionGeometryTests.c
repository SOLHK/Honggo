#include "../src/DockSelectionGeometry.h"
#include <assert.h>
#include <stdio.h>

static void near(double actual, double expected) {
    assert(fabs(actual - expected) < 0.00001);
}

int main(void) {
    const double padWidths[]={820,1180}, padHeights[]={1180,820};
    for(unsigned i=0;i<2;i++) {
        double w=padWidths[i],h=padHeights[i];
        near(HGADockConfiguredRowWidth(w,h,0.55,0,3,3,0.9),282);
        near(HGADockConfiguredRowWidth(w,h,0.725,0,3,3,0.9),(282+w*0.9)/2);
        near(HGADockConfiguredRowWidth(w,h,0.9,0,3,3,0.9),w*0.9);
        near(HGADockConfiguredRowWidth(w,h,0.55,56,2,3,0.9),188+56);
        near(HGADockConfiguredRowWidth(w,h,1,0,3,3,0.9),w-8);
    }
    near(HGADockConfiguredRowWidth(844,390,0.55,0,3,3,0.9),844*0.55);
    const double screens[] = {320, 393, 430, 440};
    const double heights[] = {44, 58, 80};
    for (unsigned screen = 0; screen < 4; screen++) {
        for (unsigned count = 1; count <= 4; count++) {
            double total = HGADockRowWidth(screens[screen], 0.90, 66, count, 4, true);
            double width = total - 66;
            double slot = width / count;
            assert(slot >= 44 && total <= screens[screen] - 8);
            near(slot, (screens[screen] * 0.90 - 66) / 4);
            near(HGADockRowWidth(screens[screen], 0.94, 66, count, 4, false), screens[screen] * 0.94);
            for (unsigned h = 0; h < 3; h++) {
                double height = heights[h];
                for (unsigned i = 0; i < count; i++) {
                    double center = (i + 0.5) * slot;
                    HGADockSelectionBounds rest = HGADockSelectionBoundsForState(center,width,height,slot,false);
                    double inset = height * 4.0 / 62.0;
                    near(rest.y, inset);
                    near(rest.y + rest.height, height - inset);
                    if (i == 0) near(rest.x, inset);
                    if (i + 1 == count) near(rest.x + rest.width, width - inset);
                    if (i > 0 && i + 1 < count) near(rest.x + rest.width / 2, center);
                    assert(rest.x < center && rest.x + rest.width > center);
                    if (count > 1) assert(rest.width >= slot && rest.width <= slot * 1.075 + 0.00001);
                    HGADockSelectionBounds held = HGADockSelectionBoundsForState(center,width,height,slot,true);
                    assert(held.width > rest.width && held.height > rest.height);
                    assert(held.height <= height * 1.05);
                    assert(held.y < 0 && held.y + held.height > height);
                    assert(held.x >= 0 && held.x + held.width <= width + 0.00001);
                    if (i == 0) near(held.x, 0);
                    if (i + 1 == count) near(held.x + held.width, width);
                }
                if (count > 1) {
                    HGADockSelectionBounds centered = HGADockSelectionBoundsForState(slot*0.5,width,height,slot,true);
                    HGADockSelectionBounds crossing = HGADockSelectionBoundsForState(slot,width,height,slot,true);
                    assert(crossing.width > centered.width && crossing.height < centered.height);
                    near(crossing.x+crossing.width/2,slot);
                    HGADockSelectionBounds forward = HGADockSelectionBoundsForState(slot*0.8,width,height,slot,true);
                    HGADockSelectionBounds reverse = HGADockSelectionBoundsForState(slot*1.2,width,height,slot,true);
                    near(forward.width,reverse.width);
                    near(forward.height,reverse.height);
                    double x = width / 2 - 1;
                    HGADockSelectionBounds drag = HGADockSelectionBoundsForState(x,width,height,slot,true);
                    near(drag.x + drag.width / 2, x);
                }
            }
        }
    }
    puts("Dock row, end coverage and pressed/drag geometry passed");
}
