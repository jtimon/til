#include "library_namespace_a.h"
#include "library_namespace_b.h"
#include <stdlib.h>

int main(int argc, char **argv) {
    if (argc == 3) {
        if (argv[1][0] == 'u') {
            til_library_x5fnamespace_x5fb__library_namespace_b_parse_u64(argv[2]);
        } else {
            til_library_x5fnamespace_x5fa__library_namespace_a_parse_i64(argv[2]);
        }
        return 0;
    }
    if (argc == 2) {
        return (int)til_library_x5fnamespace_x5fa__library_namespace_a_core_failure(atoi(argv[1]));
    }
    til_library_x5fnamespace_x5fa__Simd__Bool_n1_4 mask = {.lane0=1, .lane1=0, .lane2=0, .lane3=1};
    mask = til_library_x5fnamespace_x5fa__library_namespace_a_invert_mask(mask);
    if (mask.lane0 || !mask.lane1 || !mask.lane2 || mask.lane3) return 100;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_value() != 21) return 1;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_value() != 42) return 2;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_link_value() != 21) return 3;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_link_value() != 42) return 4;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_extra_link_value() != 22) return 5;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_count != 17) return 6;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_state != 23) return 7;
    if (til_library_x5fnamespace_x5fa__BindingPoint_COUNT != 5) return 8;
    if (til_library_x5fnamespace_x5fa__BindingPoint_STATE != 6) return 9;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_global_sum() != 51) return 10;
    til_library_x5fnamespace_x5fa__library_namespace_a_state = 30;
    til_library_x5fnamespace_x5fa__BindingPoint_STATE = 8;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_global_sum() != 60) return 11;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_origin.scalar != 19) return 12;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_point_state.scalar != 20) return 13;
    til_library_x5fnamespace_x5fa__library_namespace_a_point_state.scalar = 24;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_point_state.scalar != 24) return 14;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_core_string() != 5) return 15;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_core_string() != 3) return 16;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_parse_i64("-9223372036854775808") != (-9223372036854775807LL - 1)) return 17;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_parse_i64("9223372036854775807") != 9223372036854775807LL) return 18;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_parse_i64("-0x2_a") != -42) return 19;
    if (!til_library_x5fnamespace_x5fa__library_namespace_a_parse_narrow("0b10_1010")) return 20;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_parse_i64("0o52") != 42) return 21;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_parse_u64("18446744073709551615") != 18446744073709551615ULL) return 22;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_parse_u64("-1") != 18446744073709551615ULL) return 23;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_parse_u64("-9223372036854775808") != 9223372036854775808ULL) return 24;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_parse_f32("1_250.5tail", 7) != 1250.5f) return 25;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_parse_f32("1.25tail", 4) != 1.25f) return 26;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_parse_f64("1_250.5tail", 7) != 1250.5) return 27;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_parse_f64("1.25e2tail", 6) != 125.0) return 28;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_split_count("alpha|beta|gamma", "|") != 3) return 29;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_split_count("a||b", "|") != 3) return 30;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_split_count("short", "longer") != 1) return 31;
    if (til_library_x5fnamespace_x5fa__library_namespace_a_split_count("short", "") != 1) return 32;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_join_count("alpha|beta|gamma", "|", ":") != 16) return 33;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_join_count("a||b", "|", "-") != 4) return 34;
    if (til_library_x5fnamespace_x5fb__library_namespace_b_join_count("", "|", "-") != 0) return 35;
    // Both libraries clone and drop an Any whose type only that library knows.
    // A shared dispatcher either collides at static link or picks the wrong DSO.
    til_library_x5fnamespace_x5fa__library_namespace_a_copy_point(41);
    if (til_library_x5fnamespace_x5fb__library_namespace_b_copy_item(42) != 42) return 36;
    if (til_library_x5fnamespace_x5fb__BindingAnyItem_drops != 2) return 37;
    return 0;
}
