/* The apploader as it lies on the disc. 32 bytes of header, then everything the console puts at 0x81200000. The variables
   are part of the image too, so nothing has to clear them
*/
ENTRY(ApploaderEntry)

SECTIONS
{
    .header 0x811FFFE0 :
    {
        KEEP(*(.header))
    }

    .image 0x81200000 :
    {
        *(.text .text.*)
        *(.rodata .rodata.* .sdata2 .sdata2.*)
        *(.data .data.* .sdata .sdata.*)
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(32);
    }

    ApploaderSize = SIZEOF(.image);

    /DISCARD/ :
    {
        *(.comment .gnu.attributes .eh_frame .eh_frame_hdr .note .note.*)
    }
}

ASSERT(0x20 == SIZEOF(.header), "The apploader's header isn't 32 bytes")
ASSERT(0x81300000 >= 0x81200000 + SIZEOF(.image), "The apploader reaches the console's own program at 0x81300000")
