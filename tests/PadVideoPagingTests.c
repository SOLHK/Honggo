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
    // The tab container is 54pt shorter than the scene. Its collection
    // already reserves 60pt. The window remains the basis in both directions.
    assert(HGAPadPageHeight(820,1126,760)==1066);
    double page=760;
    for(int turn=0;turn<20;turn++) {
        page=HGAPadFeedPageHeight(820,1180,1126,page);
        assert(page==1120);
        assert(HGAPadFeedPageHeight(820,1180,1126,page)==1120);
        assert(HGAPadRestingOffset(1520,760,page,2)==2240);
        page=HGAPadFeedPageHeight(1180,820,766,page);
        assert(page==760);
        assert(HGAPadRestingOffset(2240,1120,page,2)==1520);
    }
    assert(HGAPadFeedPageHeight(820,1180,1126,766)==1126);
    assert(HGAPadFeedPageHeight(1180,820,766,1126)==766);
    assert(HGAPadMatchesPreviousSlot(3540,1180,820,3));
    assert(HGAPadMatchesPreviousSlot(1640,820,1180,2));
    assert(!HGAPadMatchesPreviousSlot(2460,1180,820,3));
    assert(!HGAPadMatchesPreviousSlot(1800,1180,820,2));
    assert(!HGAPadMatchesPreviousSlot(0,1180,820,0));
    puts("PASS: iPad page heights, reservations and settled offsets");
    return 0;
}
