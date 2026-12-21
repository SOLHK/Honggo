#include "../src/PadVideoPaging.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    const double reserves[] = {0, 60, 85};
    for (size_t i=0; i<sizeof(reserves)/sizeof(reserves[0]); ++i) {
        double landscape=820-reserves[i], portrait=1180-reserves[i];
        assert(HGAPadPageHeight(820,1180,landscape)==portrait);
        assert(HGAPadPageHeight(1180,820,portrait)==landscape);
        assert(HGAPadPageHeight(820,1180,portrait)==portrait);
        assert(HGAPadPageHeight(1180,820,landscape)==landscape);
        for (int index=0; index<=100; ++index) {
            assert(HGAPadRestingOffset(index*landscape,landscape,portrait,index)==index*portrait);
            assert(HGAPadRestingOffset(index*portrait,landscape,portrait,index)==index*portrait);
            assert(HGAPadRestingOffset(index*portrait,portrait,landscape,index)==index*landscape);
        }
    }
    assert(HGAPadPageHeight(820,1180,610)==610);

    // 7.4.9 outer feed pre-subtracts 60pt on listRoot (820x1120 portrait, 1180x760 landscape)
    // inside full window (820x1180 / 1180x820). Resolved height must never double-subtract 60pt.
    assert(HGAPadResolvedPageHeight(1180,760,1180,820,1120)==760);
    assert(HGAPadResolvedPageHeight(820,1120,820,1180,760)==1120);
    assert(HGAPadResolvedPageHeight(1180,760,1180,820,760)==760);
    assert(HGAPadResolvedPageHeight(820,1120,820,1180,1120)==1120);
    // 7.4.7 outer feed (full-window listRoot with 60pt collection reserve) and inner drama (0pt reserve):
    assert(HGAPadResolvedPageHeight(1180,820,1180,820,1120)==760);
    assert(HGAPadResolvedPageHeight(820,1180,820,1180,760)==1120);
    assert(HGAPadResolvedPageHeight(1180,820,1180,820,1180)==820);
    assert(HGAPadResolvedPageHeight(820,1180,820,1180,820)==1180);

    // Reject half-rotated outer-feed viewports that caused 275pt portrait and 360pt landscape black bars:
    assert(!HGAPadRootViewportMatchesWindow(1180,1120,820,1180));
    assert(!HGAPadRootViewportMatchesWindow(820,760,1180,820));
    assert(!HGAPadRootViewportMatchesWindow(820,1120,1180,820));
    assert(!HGAPadRootViewportMatchesWindow(1180,760,820,1180));
    assert(HGAPadRootViewportMatchesWindow(820,1120,820,1180));
    assert(HGAPadRootViewportMatchesWindow(1180,760,1180,820));
    assert(HGAPadRootViewportMatchesWindow(820,1180,820,1180));
    assert(HGAPadRootViewportMatchesWindow(1180,820,1180,820));
    assert(HGAPadRootViewportMatchesWindow(1024,708,1024,768));

    // Horizontal category pager slot origin.x preservation across iPad rotations:
    for (long long page=0; page<=5; ++page) {
        assert(HGAPadResolveHorizontalPageOriginX((double)page*820.0,820.0,1180.0,-1)==(double)page*1180.0);
        assert(HGAPadResolveHorizontalPageOriginX((double)page*1180.0,1180.0,820.0,-1)==(double)page*820.0);
        assert(HGAPadResolveHorizontalPageOriginX((double)page*1180.0,820.0,1180.0,-1)==(double)page*1180.0);
        assert(HGAPadResolveHorizontalPageOriginX((double)page*820.0,1180.0,820.0,-1)==(double)page*820.0);
    }
    // 4:3 iPad (768x1024) 3*1024 == 4*768 disambiguation via authoritative page index:
    assert(HGAPadResolveHorizontalPageOriginX(3072.0,1024.0,768.0,3)==3.0*768.0);
    assert(HGAPadResolveHorizontalPageOriginX(3072.0,768.0,1024.0,4)==4.0*1024.0);

    puts("PASS: iPad page heights, reservations and settled offsets");
    return 0;
}
