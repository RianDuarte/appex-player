// Data byte for .data section
// Compile: cl.exe /c /GS- /GR- /Zl /kernel /FAsc data.c
// Then extract .data section bytes

__declspec(allocate(".data")) volatile unsigned char payload_data = 'C';
void _dummy(void) { }
