#include "module_vector_pair.h"

int main(void) {
    return !(til_module_x5fvector_x5fpair__sum8(2.0f) == 16.0f &&
             til_module_x5fvector_x5fpair__sum16(2.0f) == 32.0f &&
             til_module_x5fvector_x5fpair__sum8_again(-1.0f) == -8.0f);
}
