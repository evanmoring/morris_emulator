#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

// https://dpvipracollege.in/wp-content/uploads/2023/01/Digital-Logic-Computer-Design.pdf

#define MEM_SIZE 4096
#define DEBUG 1
#define CLOCK_HZ 1000
#define TICK_LENGTH 1000000 / CLOCK_HZ

pthread_t input_thread;
long int last_tick;

// memory unit
int16_t mu[MEM_SIZE];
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

void print_bits(int to_print, int bits){
    for(int i = bits - 1 ; i >= 0; i--){
        printf("%d", (to_print >> i) & 1);
    }
    printf("\n");
}

void log_all(){
    printf("\n\nPROGRAM CONTROL REGISTER pc_r:\n0x%04X\n", pc_r);
    printf("\nPROGRAM:\n");
    int context = 3;
    for(int i = pc_r - context; i < pc_r + context; i++){
        if(i>= 0 && i < MEM_SIZE){
            printf("%04x", i);
            if(i == pc_r){
                printf("->");
            }
            else{
                printf("  ");
            }
            printf("0x%04X\n", mu[i]);
        }
    }
    printf("\nACCUMULATOR REGISTER a_r:\n0x%04X\n"   , a_r);
    print_bits(a_r, 16);
    printf("\nEXTENDED BIT (ACC CARRY) e_ff:\n%01X\n"   , e_ff);
}

void* input_handler(){
    while (1){
        scanf("%2hX", &input_r);
        // set enable bit
        input_r = input_r | 0x0100; 
        printf("Accepted value: %04X\n", input_r);
    }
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
    pc_r = ma - 1; // we're incrementing this after so add 1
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
    //log_all();
    pthread_cancel(input_thread);
    exit(0);
}

// pg 471, input / output
void SKI(){
    if(input_r>>8){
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
    printf("OUTPUT %04X\n", output_r);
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

void initialize(char* fn){
    FILE *fptr;
    // TODO validate file for length
    fptr = fopen(fn, "rb");
    size_t read_size = fread(mu, 2, MEM_SIZE, fptr);
    fclose(fptr);
}

void initialize_dummy(){
    mu[0x100] = 10;
    mu[0x101] = 5;
    mu[0] = 0x1100; // ADD 0x100
    mu[1] = 0x1101; // ADD 0x101
    mu[2] = 0x6001; // HLT
}

void higher_codes(){
    int ci = mu[pc_r];
    switch(ci){
        case 0x6800:
            CLA();
            break;
        case 0x6400:
            CLE(); 
            break; 
        case 0x6200:
            CMA();
            break;
        case 0x6100:
            CME();
        case 0x6080:
            SHR();
            break;
        case 0x6040:
            SHL();
            break;
        case 0x6020:
            INC();
            break;
        case 0x6010:
            SPA();
            break;
        case 0x6008:
            SNA();
            break;
        case 0x6004: 
            SZA();
            break;
        case 0x6002:
            SZE();
            break;
        case 0x6001:
            HLT();
            break;
        case 0x7800:
            SKI();
            break;
        case 0x7400:
            INP();
            break;
        case 0x7200:
            SKO();
            break;
        case 0x7100:
            OUT();
            break;
    }
}

long int get_usec(){
    struct timeval rawtime;
    gettimeofday(&rawtime, NULL);
    return rawtime.tv_sec * 1000000 + rawtime.tv_usec;
}

void process_line(){
    printf("PROCESS LINE: %04X 0x%04X\n", pc_r, mu[pc_r]);
    long int current_time = get_usec();
    while(last_tick + TICK_LENGTH > current_time){
        current_time = get_usec();
    }
    last_tick = current_time;
    int ci = mu[pc_r] >> 12;
    int mem = mu[pc_r] & 0x0FFF;
    switch(ci){
        case 0:
            AND(mem);
            break;
        case 1:
            ADD(mem);
            break;
        case 2:
            STO(mem);
            break;
        case 3:
            ISZ(mem);
            break;
        case 4:
            BSB(mem);
            break;
        case 5:
            BUN(mem);
            break;
        case 6:
            higher_codes();
            break;
        case 7:
            higher_codes();
            break;
    }
    //log_all();
}

int main(int argc, char *argv[]){
    pthread_create(&input_thread, NULL, input_handler, NULL);

    // argv[1] is filename
    initialize(argv[1]);
    last_tick = get_usec();
    while(1){
        if(pc_r >= MEM_SIZE){
            return 1;
        }
        process_line();
        //log_all();
        //next instruction
        pc_r++;
    }
    //test_SHR();
    //test_SHL();
    return 0;
}
