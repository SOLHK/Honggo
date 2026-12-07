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
    puts("PASS: iPad page heights, reservations and settled offsets");
    return 0;
}
