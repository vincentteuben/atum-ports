/* Independent image-v2 kernel: no bootloader header or host dependencies. */
int kernel(void* context)
{
    int* value = (int*)context;
    *value += 1;
    return *value;
}
