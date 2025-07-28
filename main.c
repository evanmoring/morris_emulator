#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

// https://dpvipracollege.in/wp-content/uploads/2023/01/Digital-Logic-Computer-Design.pdf

// memory unit
int16_t mu[4096];
// program control register 12 bits 
int16_t pc_r; 
// accumulator register
int16_t a_r; 
// instruction register 4 bits
int8_t i_r;
// memory buffer register 16 bits
int16_t mb_r;
// output register 9 bits
int16_t output_r;
// input register 9 bits
int16_t input_r;
// sequence register 2 bits
int8_t s_r;
// start stop flip flop
int8_t ss_ff;
// extended flip flop
int8_t e_ff;

// AND M 0 AND to A
// ADD M 1 add to A
// ISZ M 2 increment and skip next instruction if 0
// STO M 3 store A
// BSB M 4 branch to subroutine
// BUN M 5 branch unconditionally


typedef struct {
    int x;
    int y;
} Point;

Point* asdf(Point* point){
    printf("x: %d\n", point->x);
    point->x = 5;
    return point;
}

void log_all(){
    printf("pc_r:   %d\n"   , pc_r);
    printf("a_r:    %d\n"   , a_r);
    printf("e_ff:   %d\n"   , e_ff);
}

// page 466

void AND(int ma){
    a_r = a_r & mu[ma];    
} 

void ADD(int ma){
    const int16_t tmp = mu[ma];
    int16_t o = a_r + mu[ma];
    // set carry bit
    // if msb for the operands are the same 
    // and msb for an operand and the output are different
    e_ff = !(tmp >> 15 | ma >> 15) && (tmp >> 15 | o >> 15);
    a_r = a_r + mu[ma];
}

void ISZ(int ma){
    if(! ++mu[ma]){
        pc_r++;
    };
}

void BSB(int ma){
    // TODO doublecheck
    mu[ma] = pc_r + 0x5000; // 5 is the op code
    pc_r = ma + 1;
}

void BUN(int ma){
    pc_r = ma;
}

void STO(int ma){
    mu[ma] = a_r;
}

// pg 470
void CLA(){
    a_r = 0;
}

void CLE(){
    e_ff = 0;
}

void CMA(){
    // complement A register
    a_r = ~a_r;
    a_r++;
}

void CME(){
    // complement E flip flop
    e_ff = ~e_ff; 
    e_ff++;
}

void SHL(){
    const int16_t tmp = e_ff;
    e_ff = a_r >> 15 & 1;
    a_r = a_r << 1;
    a_r += tmp;
}

void SHR(){
    int16_t tmp = e_ff;
    tmp <<= 15;
    e_ff = a_r & 1;
    a_r = a_r >> 1;
    a_r += tmp;
}

void INC(){
    a_r += 1;
}

void SPA(){
    if(!(a_r>>15)){
        pc_r += 1;
    }
}

void SNA(){
    if((a_r>>15)){
        pc_r += 1;
    }
}

void SZA(){
    if(a_r == 0){
        pc_r += 1;
    }
}

void SZE(){
    if(e_ff == 0){
        pc_r += 1;
    }
}

void HLT(){
    exit(0);
}

// pg 471, input / output
void SKI(){
    if(input_r>>9){
        pc_r += 1;
    }
}

void INP(){
    input_r &= 255; // 9th bit
    a_r = input_r;
}

void SKO(){
    if(output_r>>9){
        pc_r += 1;
    }
}

void OUT(){
    output_r = a_r & 255;
}

void print_bits(int to_print, int bits){
    printf("%d\n", bits);
    for(int i = bits - 1 ; i >= 0; i--){
        printf("%d", (to_print >> i) & 1);
    }
    printf("\n");
}

void test_SHR(){
    e_ff = 0;
    a_r = 7;
    SHR();
    assert(a_r == 3);
    assert(e_ff == 1);
    e_ff = 1;
    a_r = 2;
    SHR();
    assert(a_r == -32767);
    assert(e_ff == 0);
}

void test_SHL(){
    e_ff = 0;
    a_r = -7; 
    SHL();
    assert(a_r == -14);
    assert(e_ff == 1);
    e_ff = 1;
    a_r = 3;
    SHL();
    assert(a_r == 7);
    assert(e_ff == 0);
}

int main(){
    test_SHR();
    test_SHL();
    return 0;
    int ex_a;
    int* example_a = &ex_a;
    printf("%p\n", example_a);
    int ex_b[1000];
    int* example_b = &ex_b[0];
    printf("A:  %p B: %p\n", example_a, example_b);
    printf("differences: %ld\n", example_a - example_b);
    int ex_c[1000];
    int* example_c = &ex_c[0];
    printf("A:  %p C: %p\n", example_a, example_c);
    printf("differences: %ld\n", example_a - example_c);

    if(example_a > example_b){
        printf("stack is shrinking");
    }
    else{
        printf("stack is growing");
    }
    return 0;
    int16_t sa= 0xfff0;
    sa = sa >> 15;
    printf("%X\n", sa);
    printf("%d\n", sa);
    sa = ~sa++;
    sa ++;
    printf("%X\n", sa);
    printf("%d\n", sa);
    sa = ~sa;
    sa ++;
    int16_t sb = 0xfff0;
    int16_t sc = sa + sb;
    printf("%X\n", sa);
    printf("%d\n", sa);
    return 0;
    Point point;
    point.x = 1;
    
    point.y = 2;
    int a, b;
    printf("Size of int8_t: %zu bytes\n", sizeof(int8_t));
    a = 1;
    b = 2;
    int* p = &a;
    int* p2 = &b;
    printf("Value at address: %p\n", p2);
    Point* point_p = asdf(&point);

    // assign point to the value point_p is pointing to
    point = *point_p;
    printf("x: %d\n", point.x);
    return a + b;
}
