#include "maine/patch-scan.h"

#include <cassert>

int main()
{
    using namespace fallout::maine;
    assert(defaultPatchNumber("patch000.dat") == 0);
    assert(defaultPatchNumber("PATCH014.DAT") == 14);
    assert(defaultPatchNumber("patch999.dat") == 999);
    for (const auto* name : {"patch22.dat", "patch1000.dat", "patch0x0.dat",
            "patch003.dat.bak", "dir/patch003.dat", "patch002.zip"}) {
        assert(defaultPatchNumber(name) == -1);
    }
    std::array<bool, numberedPatchCount> present;
    assert(findDefaultPatches("Game-Data", present));
    assert(present[1]);
    assert(!findDefaultPatches("Game-Data/patch001.dat", present));
}
