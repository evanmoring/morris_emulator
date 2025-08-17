#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define MEM_SIZE 4096

int16_t mu[MEM_SIZE]; 

struct Label {
    char s[50];
    int16_t address;
};

struct Labels {
    struct Label arr[MEM_SIZE];
    int length;
};

struct Labels labels;

int16_t handle_memory_line(char * full_string){
    char inst_buf[4];
    char mem_buf[6];
    int16_t o;
    memcpy(&inst_buf, full_string, 3);
    strcpy (inst_buf + 3, "\0");
    memcpy(&mem_buf, full_string + 4, 5);
    strcpy(mem_buf + 5, ""); // properly terminate string
    if(!strcmp("AND", inst_buf)){
        o = 0x0000;
    }
    if(!strcmp("ADD", inst_buf)){
        o = 0x1000;
    }
    if(!strcmp("STO", inst_buf)){
        o = 0x2000;
    }
    if(!strcmp("ISZ", inst_buf)){
        o = 0x3000;
    }
    if(!strcmp("BSB", inst_buf)){
        o = 0x4000;
    }
    if(!strcmp("BUN", inst_buf)){
        o = 0x5000;
    }
    int lab_flag = 0;        

    // use label address if label, else use literal
    for(int i = 0; i < labels.length; i++){
        struct Label l = labels.arr[i];
        if(!strcmp(mem_buf, l.s)){
            o += l.address;
            lab_flag = 1;
        }
    }
    if(!lab_flag){
        o += (int)strtol(mem_buf, NULL, 0);
    }

    return o;
}

int main(int argc, char *argv[]){
    labels.length = 0;

    if(argc != 3){
        printf("Takes two arguments: input file path and output filepath\n");
    }

    FILE *fptr;
    FILE *optr;
    // TODO validate file
    fptr = fopen(argv[1], "r");
    optr = fopen(argv[2], "wb");
    if(!fptr){
        printf("\nCouldn't read file\n");
        return 1;
    }
    if(!optr){
        printf("\nCouldn't create file\n");
        return 1;
    }
    
    char buf[100];
    char inst_buf[4];
    char mem_add_buff[4];
    int16_t to_write;
    int counter = 0;
    char cleaned_insts[MEM_SIZE][16];
    
    if(fptr == NULL){
        return 1;
    }
    // first pass, sort labels and instructions
    int inst_index = 0;
    while(fgets(buf, 16, fptr) != NULL){
        memcpy(&inst_buf, &buf, 3);
        strcpy (inst_buf + 3, "\0");
        if(!strcmp(inst_buf, "LAB")){
            struct Label *l = &labels.arr[labels.length];
            strncpy(l->s, buf + 4, 12); 
            l->address = inst_index;
            labels.length ++;
        } 
        else if(!strcmp(inst_buf, "###")){
            // skip comments
            continue;
        }
        else{
            memcpy(cleaned_insts[inst_index], buf, 16);
            inst_index++;
        }
    }
    printf("\n\nINSTRUCTIONS:\n");
    for (int i =0; i < inst_index; i++){
        printf("%s",cleaned_insts[i]);
        memcpy(&inst_buf, cleaned_insts[i], 3);
        strcpy (inst_buf + 3, "\0");
        if(!strcmp(inst_buf, "CLA")){
            to_write = 0x6800;
        }
        else if(!strcmp(inst_buf, "CLE")){
            to_write = 0x6400;
        }
        else if(!strcmp(inst_buf, "CMA")){
            to_write = 0x6200;
        }
        else if(!strcmp(inst_buf, "CME")){
            to_write = 0x6100;
        }
        else if(!strcmp(inst_buf, "SHR")){
            to_write = 0x6080;
        }
        else if(!strcmp(inst_buf, "SHL")){
            to_write = 0x6040;
        }
        else if(!strcmp(inst_buf, "INC")){
            to_write = 0x6020;
        }
        else if(!strcmp(inst_buf, "SPA")){
            to_write = 0x6010;
        }
        else if(!strcmp(inst_buf, "SNA")){
            to_write = 0x6008;
        }
        else if(!strcmp(inst_buf, "SZA")){
            to_write = 0x6004;
        }
        else if(!strcmp(inst_buf, "SZE")){
            to_write = 0x6002;
        }
        else if(!strcmp(inst_buf, "HLT")){
            to_write = 0x6001;
        }
        else if(!strcmp(inst_buf, "SKI")){
            to_write = 0x7800;
        }
        else if(!strcmp(inst_buf, "INP")){
            to_write = 0x7400;
        }
        else if(!strcmp(inst_buf, "SKO")){
            to_write = 0x7200;
        }
        else if(!strcmp(inst_buf, "OUT")){
            to_write = 0x7100;
        }
        else{
            to_write = handle_memory_line(cleaned_insts[i]);
        }
        fwrite(&to_write, sizeof(to_write), 1, optr);  
        counter ++;
    }
    fclose(fptr);
    int16_t zero = 0x0000;
    while(counter++ < MEM_SIZE){
        fwrite(&zero, sizeof(zero), 1, optr);  
    }
    fclose(optr);
    
    return 0;
}
