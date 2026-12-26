/*What a GameCube runs first from a disc. It loads the program and the disc's file table, then says where the program starts.
  The console reads this file's image from 0x2440 of the disc to 0x81200000 and calls ApploaderEntry, which hands it three
  functions. It then calls nextRead until that has nothing left to read, does each read itself, and jumps to where
  getProgramStart points. Written from the documented interface, without anyone else's apploader.
  It can't use libogc, which starts with the program. Built by cmake/Apploader.cmake
*/
#include <stdint.h>

typedef void (*Report)(const char* format, ...);
typedef void (*InitFunction)(Report report);
typedef int (*ReadFunction)(void** address, uint32_t* length, uint32_t* discOffset);
typedef void* (*StartFunction)(void);

enum
{
    cacheLine = 32, //also what a disc read's address and length are multiples of
    textSectionCount = 7,
    sectionCount = 18, //the text sections, then 11 data sections
    discHeaderOffset = 0x420,
    discInfoOffset = 0x440, //what a disc says about the app, such as its region
    discInfoSize = 0x2000
};

static const uint32_t memoryEnd = 0x81800000;

//The part of the disc's header that says where things are from 0x420
struct DiscHeader
{
    uint32_t
        programOffset,
        fileTableOffset,
        fileTableSize,
        fileTableMaximumSize, //the largest one of a game on several discs
        unused[4];
};

//A .dol's header. A section that isn't used has the size 0
struct ProgramHeader
{
    uint32_t
        offsets[sectionCount],
        addresses[sectionCount],
        sizes[sectionCount],
        bssAddress, //cleared by the program itself
        bssSize,
        start,
        unused[7];
};

//The first 32 bytes on the disc, which the console reads before the rest
struct ApploaderHeader
{
    char date[16];
    void (*entry)(InitFunction*, ReadFunction*, StartFunction*);
    const char* size; //an address only by its type: the linker script sets it to the number of bytes after this header
    uint32_t
        trailerSize, //a second part some discs have
        unused;
};

void ApploaderEntry(InitFunction* init, ReadFunction* read, StartFunction* start);
extern const char ApploaderSize[];

__attribute__((section(".header"), used)) static const struct ApploaderHeader header =
{
    .date = "2026/12/26",
    .entry = ApploaderEntry,
    .size = ApploaderSize,
    .trailerSize = 0
};

//Read from the disc, so each has its cache lines to itself
__attribute__((aligned(cacheLine))) static struct DiscHeader discHeader;
__attribute__((aligned(cacheLine))) static struct ProgramHeader programHeader;

//What was asked for so far
static int
    isDiscHeaderRead,
    isProgramHeaderRead,
    isDiscInfoRead;
static uint32_t
    nextSection,
    fileTableAddress; //0 until it's read

static uint32_t roundUp(uint32_t size)
{
    return (size + cacheLine - 1) & ~(uint32_t)(cacheLine - 1);
}

static uint32_t getDiscInfoAddress(void)
{
    return (0 != fileTableAddress ? fileTableAddress : memoryEnd) - discInfoSize;
}

//The disc drive writes past the processor's cache. Emptying it first keeps old contents from covering what was read
static int request(uint32_t target, uint32_t size, uint32_t source, void** address, uint32_t* length, uint32_t* discOffset)
{
    size = roundUp(size);

    for(uint32_t line = target; target + size > line; line += cacheLine)
        __asm__ volatile("dcbf 0, %0" : : "r"(line) : "memory");

    __asm__ volatile("sync" : : : "memory");

    *address = (void*)target;
    *length = size;
    *discOffset = source;
    return 1;
}

static void init(Report report)
{
    isDiscHeaderRead = 0;
    isProgramHeaderRead = 0;
    isDiscInfoRead = 0;
    nextSection = 0;
    fileTableAddress = 0;

    if(!report)
        return;

    report("RetroFuturaGUI apploader\n");
}

//Says where in memory the disc's parts are. The console looks at them before it calls getProgramStart
static void writeAddresses(void)
{
    //Where programs look for the end of free memory (libogc too)
    *(volatile uint32_t*)0x80000034 = getDiscInfoAddress();

    //The console compares the disc's region with its own through this, and refuses the disc without it
    *(volatile uint32_t*)0x800000F4 = getDiscInfoAddress();

    if(0 == fileTableAddress)
        return;

    //The file table and its largest size
    *(volatile uint32_t*)0x80000038 = fileTableAddress;
    *(volatile uint32_t*)0x8000003C = memoryEnd - fileTableAddress;
}

//Names the next read. 0 when there's none left
static int nextRead(void** address, uint32_t* length, uint32_t* discOffset)
{
    if(!address)
        return 0;

    if(!length)
        return 0;

    if(!discOffset)
        return 0;

    if(!isDiscHeaderRead)
    {
        isDiscHeaderRead = 1;
        return request((uint32_t)&discHeader, sizeof(discHeader), discHeaderOffset, address, length, discOffset);
    }

    if(!isProgramHeaderRead)
    {
        isProgramHeaderRead = 1;
        return request((uint32_t)&programHeader, sizeof(programHeader), discHeader.programOffset, address, length, discOffset);
    }

    while(sectionCount > nextSection)
    {
        const uint32_t section = nextSection++;

        if(0 == programHeader.sizes[section])
            continue;

        return request(programHeader.addresses[section], programHeader.sizes[section], discHeader.programOffset + programHeader.offsets[section], address, length, discOffset);
    }

    if(0 == fileTableAddress && 0 != discHeader.fileTableSize)
    {
        //At the end of memory
        const uint32_t size = discHeader.fileTableSize > discHeader.fileTableMaximumSize ? discHeader.fileTableSize : discHeader.fileTableMaximumSize;
        fileTableAddress = memoryEnd - roundUp(size);
        return request(fileTableAddress, discHeader.fileTableSize, discHeader.fileTableOffset, address, length, discOffset);
    }

    if(!isDiscInfoRead)
    {
        //Right below the file table, where the program's own memory then stops
        isDiscInfoRead = 1;
        return request(getDiscInfoAddress(), discInfoSize, discInfoOffset, address, length, discOffset);
    }

    writeAddresses();
    return 0;
}

static void* getProgramStart(void)
{
    //The instruction cache may still hold what was at the program's place before
    for(uint32_t section = 0; textSectionCount > section; ++section)
    {
        const uint32_t address = programHeader.addresses[section];

        for(uint32_t line = address; address + programHeader.sizes[section] > line; line += cacheLine)
            __asm__ volatile("icbi 0, %0" : : "r"(line) : "memory");
    }

    __asm__ volatile("sync\n\tisync" : : : "memory");
    return (void*)programHeader.start;
}

void ApploaderEntry(InitFunction* initFunction, ReadFunction* readFunction, StartFunction* startFunction)
{
    if(!initFunction)
        return;

    if(!readFunction)
        return;

    if(!startFunction)
        return;

    *initFunction = init;
    *readFunction = nextRead;
    *startFunction = getProgramStart;
}
