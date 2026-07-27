#include <stdio.h>
#include "raylib.h"
#include "raymath.h"

Color black = {0,0,0,255};
Color white = {255,255,255,255};
typedef unsigned char uint8;
typedef unsigned short uint16;
void exit(int status);
uint8 KEYS[0x10];
uint8 font[80] =
{
    0xF0, 0x90, 0x90, 0x90, 0xF0, //0
    0x20, 0x60, 0x20, 0x20, 0x70, //1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, //2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, //3
    0x90, 0x90, 0xF0, 0x10, 0x10, //4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, //5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, //6
    0xF0, 0x10, 0x20, 0x40, 0x40, //7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, //8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, //9
    0xF0, 0x90, 0xF0, 0x90, 0x90, //A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, //B
    0xF0, 0x80, 0x80, 0x80, 0xF0, //C
    0xE0, 0x90, 0x90, 0x90, 0xE0, //D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, //E
    0xF0, 0x80, 0xF0, 0x80, 0x80  //F
};

uint8 screen[64][32];

uint8 running=1;

uint8 MEM[0x1000];
uint8 V[0x10];
uint16 I;

uint8 delay;
uint8 sound;


uint16 PC;
uint8 SP;
uint16 stack[0x10];

float timeaccumulator=0;

void push(uint16 addr){
    stack[SP]=addr;
    SP++;
}

uint16 pop(){
    uint16 value = stack[SP-1];
    SP--;
    return value;
}


void chip8init(){
    for (int i=0;i<0x1000;i++){
        MEM[i]=0;
    }
    I=0;
    delay=0;
    sound=0;
    PC=0x200;
    SP=0;
    for (int i=0;i<0x10;i++){
        stack[i]=0;
        V[i]=0;
    }
    for (int i=0;i<80;i++){
        MEM[i]=font[i];
    }
    for (int x=0;x<64;x++){
        for (int y=0;y<32;y++){
            screen[x][y]=0;
        }
    }
}

uint8 readbit(uint8 byte,int i) {
    uint8 bit = (byte >> i) & 1;
    return bit;
}

/*int ColorIsEqual(Color c1, Color c2) {
    return (c1.r == c2.r) && (c1.g == c2.g) &&
           (c1.b == c2.b) && (c1.a == c2.a);
}*/

void execute(uint8 val1,uint8 val2){
    uint8 type=(val1 >> 4) & 0xF;
    uint8 arg1=val1 & 0xF;
    uint8 arg2=(val2 >> 4) & 0xF;
    uint8 arg3=val2 & 0xF;
    switch (type){
        default:
            printf("ERROR:opcode %x%x doesn't exist\n",val1,val2);
            break;
        case 0x0:
            switch (val2){
                case 0xe0:
                    for (int x=0;x<64;x++){
                        for (int y=0;y<32;y++){
                            screen[x][y]=0;
                        }
                    }
                    break;
                case 0xee:{
                    uint16 addr=pop();
                    PC=addr;
                    break;
                }
            }
            break;
        case 0x1:
            PC=(arg1 << 8) | val2;
            break;
        case 0x2:
            push(PC);
            PC=(arg1 << 8) | val2;
            break;
        case 0x3:
            if (V[arg1]==val2){
                PC+=2;
            }
            break;
        case 0x4:
            if (V[arg1]!=val2){
                PC+=2;
            }
            break;
        case 0x5:
            if (arg3==0){
                if (V[arg1]==V[arg2]){
                    PC+=2;
                }
            }
            else{
                printf("ERROR:opcode %x%x doesn't exist\n",val1,val2);
            }
            break;
        case 0x6:
            V[arg1]=val2;
            break;
        case 0x7:
            V[arg1]+=val2;
            break;
        case 0x8:
            switch (arg3){
                case 0x0:
                    V[arg1]=V[arg2];
                    break;
                case 0x1:
                    V[arg1]=V[arg1] | V[arg2];
                    break;
                case 0x2:
                    V[arg1]=V[arg1] & V[arg2];
                    break;
                case 0x3:
                    V[arg1] = V[arg1] ^ V[arg2];
                    break;
                case 0x4:{
                    int result = V[arg1] + V[arg2];
                    V[arg1] = V[arg1] + V[arg2];
                    if (result>255){
                        V[0xf]=1;
                    }
                    else{
                        V[0xf]=0;
                    }
                    break;
                    }
                case 0x5:
                    if (V[arg1]>=V[arg2]){
                        V[0xf]=1;
                    }
                    else{
                        V[0xf]=0;
                    }
                    V[arg1] = V[arg1] - V[arg2];
                    break;
                case 0x6:
                    if ((V[arg1]&0x01)==1){
                        V[0xf]=1;
                    }
                    else{
                        V[0xf]=0;
                    }
                    V[arg1] = V[arg1]/2;
                    break;
                case 0x7:
                    if (V[arg2]>=V[arg1]){
                        V[0xf]=1;
                    }
                    else{
                        V[0xf]=0;
                    }
                    V[arg1] = V[arg2] - V[arg1];
                    break;
                case 0xe:
                    if (((V[arg1]&0x80)>> 7)==1){
                        V[0xf]=1;
                    }
                    else{
                        V[0xf]=0;
                    }
                    V[arg1] = V[arg1]*2;
                    break;
            }
            break;
        case 0x9:
            if (arg3==0){
                if (V[arg1]!=V[arg2]){
                    PC+=2;
                }
            }
            else{
                printf("ERROR:opcode %x%x doesn't exist\n",val1,val2);
            }
            break;
        case 0xa:
            I = (arg1 << 8) | val2;
            break;
        case 0xb:
            PC = ((arg1 << 8) | val2)+V[0] ;
            break;
        case 0xc:
            V[arg1]=(GetRandomValue(0,255) & val2);
            break;
        case 0xd:{
            V[0xf]=0;
            for (int i = 0; i < arg3; i++) {
                for (int j = 0; j < 8; j++) {
                    int x = (V[arg1] + j) % 64;
                    int y = (V[arg2] + i) % 32;
                    uint8 bit = readbit(MEM[I + i], 7 - j);

                    if (bit == 1) {
                        if (screen[x][y] == 1) {
                            screen[x][y] = 0;
                            V[0xF] = 1;
                        } else {
                            screen[x][y] = 1;
                        }
                    }
                }
            }
            break;
            }
        case 0xe:
            switch (val2){
                default:
                    printf("ERROR:opcode %x%x doesn't exist\n",val1,val2);
                    break;
                case 0x9e:
                    if (KEYS[V[arg1]]==1){
                        PC+=2;
                    }
                    break;
                case 0xa1:
                    if (KEYS[V[arg1]]==0){
                        PC+=2;
                    }
                    break;
            }
            break;
        case 0xf:
            switch (val2){
                default:
                    printf("ERROR:opcode %x%x doesn't exist\n",val1,val2);
                    break;
                case 0x07:
                    V[arg1]=delay;
                    break;
                case 0x0a:{
                    uint8 keyPressed = 0;
                        for (int i = 0; i < 0x10; i++) {
                            if (KEYS[i] == 1) {
                                V[arg1] = i;
                                keyPressed = 1;
                                break;
                            }
                        }
                        if (keyPressed == 0) {
                            PC -= 2;
                        }
                        break;
                    }
                case 0x15:
                    delay=V[arg1];
                    break;
                case 0x18:
                    sound=V[arg1];
                    break;
                case 0x1e:
                    I=I+V[arg1];
                    break;
                case 0x29:
                    I=V[arg1]*5;
                    break;
                case 0x33:
                    MEM[I]=(V[arg1]/100)%10;
                    MEM[I+1]=(V[arg1]/10)%10;
                    MEM[I+2]=V[arg1]%10;
                    break;
                case 0x55:
                    for (int i=0;i<=arg1;i++){
                        MEM[I+i]=V[i];
                    }
                    break;
                case 0x65:
                    for (int i=0;i<=arg1;i++){
                        V[i]=MEM[I+i];
                    }
                    break;

            }
            break;


    }
}

int frequency = 880;
int audioSampleRate = 44100;
float phase = 0.0f;

void SineWaveCallback(void *bufferData, unsigned int frames) {
    int16_t *buffer = (int16_t *)bufferData;

    float phaseIncrement = (2.0f * PI * frequency) / (float)audioSampleRate;

    for (unsigned int i = 0; i < frames; i++) {
        buffer[i] = (int16_t)(8000.0f * sinf(phase));

        phase += phaseIncrement;

        if (phase >= 2.0f * PI) {
            phase -= 2.0f * PI;
        }
    }
}

int
main(int argc, char *argv[])
{
    chip8init();

    FILE *f;
	if(argc < 2)
		return fprintf(stdout, "usage: %s binfile\n", argv[0]);
	else if(!(f = fopen(argv[1], "rb")))
		return fprintf(stderr, "%s: %s not found.\n", argv[0], argv[1]);
	fread(&MEM[0x200], 1, 0xE00, f);
	int scale = 15;
	InitWindow(64 * scale, 32 * scale, "CHIP-8");
	InitAudioDevice();
	SetAudioStreamBufferSizeDefault(4096);
	AudioStream beepStream = LoadAudioStream(44100, 16, 1);
	SetAudioStreamCallback(beepStream, SineWaveCallback);
    uint8 isPlayingSound = 0;
    SetTargetFPS(500);
    while(!WindowShouldClose()){

        if (IsKeyDown(KEY_ONE)){
            KEYS[1]=1;
        }
        else{
            KEYS[1]=0;
        }
        if (IsKeyDown(KEY_TWO)){
            KEYS[2]=1;
        }
        else{
            KEYS[2]=0;
        }
        if (IsKeyDown(KEY_THREE)){
            KEYS[3]=1;
        }
        else{
            KEYS[3]=0;
        }
        if (IsKeyDown(KEY_FOUR)){
            KEYS[0xc]=1;
        }
        else{
            KEYS[0xc]=0;
        }

        if (IsKeyDown(KEY_A)){
            KEYS[4]=1;
        }
        else{
            KEYS[4]=0;
        }
        if (IsKeyDown(KEY_Z)){
            KEYS[5]=1;
        }
        else{
            KEYS[5]=0;
        }
        if (IsKeyDown(KEY_E)){
            KEYS[6]=1;
        }
        else{
            KEYS[6]=0;
        }
        if (IsKeyDown(KEY_R)){
            KEYS[0xd]=1;
        }
        else{
            KEYS[0xd]=0;
        }

        if (IsKeyDown(KEY_Q)){
            KEYS[7]=1;
        }
        else{
            KEYS[7]=0;
        }
        if (IsKeyDown(KEY_S)){
            KEYS[8]=1;
        }
        else{
            KEYS[8]=0;
        }
        if (IsKeyDown(KEY_D)){
            KEYS[9]=1;
        }
        else{
            KEYS[9]=0;
        }
        if (IsKeyDown(KEY_F)){
            KEYS[0xe]=1;
        }
        else{
            KEYS[0xe]=0;
        }

        if (IsKeyDown(KEY_W)){
            KEYS[0xa]=1;
        }
        else{
            KEYS[0xa]=0;
        }
        if (IsKeyDown(KEY_X)){
            KEYS[0]=1;
        }
        else{
            KEYS[0]=0;
        }
        if (IsKeyDown(KEY_C)){
            KEYS[0xb]=1;
        }
        else{
            KEYS[0xb]=0;
        }
        if (IsKeyDown(KEY_V)){
            KEYS[0xf]=1;
        }
        else{
            KEYS[0xf]=0;
        }

        timeaccumulator += GetFrameTime();
        while (timeaccumulator >= 1.0f / 60.0f)
        {
            if (delay > 0){
                delay--;
            }
            if (sound > 0) {
                    sound--;
                    if (isPlayingSound == 0) {
                        PlayAudioStream(beepStream);
                        isPlayingSound = 1;
                    }
                } else {
                    if (isPlayingSound == 1) {
                        PauseAudioStream(beepStream);
                        isPlayingSound = 0;
                    }
                }
            timeaccumulator -= 1.0f / 60.0f;
        }

        if (running){
            PC+=2;
            execute(MEM[PC-2],MEM[PC-1]);
        }

        BeginDrawing();
        ClearBackground(BLACK);

        for (int x = 0; x < 64; x++) {
            for (int y = 0; y < 32; y++) {
                if (screen[x][y] == 1) {
                    DrawRectangle(x * scale, y * scale, scale, scale, white);
                }
            }
        }
        EndDrawing();
    }
    CloseWindow();
    UnloadAudioStream(beepStream);
    CloseAudioDevice();
}
