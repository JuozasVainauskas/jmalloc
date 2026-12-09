#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

static char *base;

static void show(const char *label, void *p) {
    printf("  %-30s %p  (base + %5td, %% 16 = %lu)\n",
           label, p, (char *)p - base, (unsigned long)((uintptr_t)p % 16));
}

static void demo_layout(void);
static void demo_reuse(void);
static void demo_shrink(void);
static void demo_hole(void);
static void demo_calloc(void);
static void demo_realloc(void);

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    base = sbrk(0);

    demo_layout();
    demo_reuse();
    demo_shrink();
    demo_hole();
    demo_calloc();
    demo_realloc();
    return 0;
}

static void demo_layout(void) {
    printf("\n1. Layout: each block = 32-byte header + payload rounded up to 16\n");
    void *a = malloc(1);
    void *b = malloc(16);
    void *c = malloc(17);
    void *d = malloc(100);
    show("a = malloc(1)", a);
    show("b = malloc(16)", b);
    show("c = malloc(17)", c);
    show("d = malloc(100)", d);
    printf("  gaps: a->b %td, b->c %td, c->d %td\n",
           (char *)b - (char *)a, (char *)c - (char *)b, (char *)d - (char *)c);
    free(a); free(b); free(c); free(d);
}

static void demo_reuse(void) {
    printf("\n2. Reuse: a freed block is handed out again (first fit)\n");
    void *x = malloc(200);
    void *guard = malloc(16);
    show("x = malloc(200)", x);
    free(x);
    void *y = malloc(150);
    show("y = malloc(150) after free(x)", y);
    printf("  same address? %s\n", x == y ? "yes" : "no");
    printf("  but no splitting: y wastes 208 - 160 = 48 bytes\n");
    free(y); free(guard);
}

static void demo_shrink(void) {
    printf("\n3. Freeing the top block gives memory back to the OS\n");
    void *before = sbrk(0);
    void *p = malloc(100000);
    void *grown = sbrk(0);
    free(p);
    void *after = sbrk(0);
    printf("  break before malloc: %p\n", before);
    printf("  break after malloc:  %p  (+%td)\n", grown, (char *)grown - (char *)before);
    printf("  break after free:    %p  (+%td)\n", after, (char *)after - (char *)before);
}

static void demo_hole(void) {
    printf("\n4. Freeing a middle block does NOT shrink the heap (fragmentation)\n");
    void *a = malloc(1000);
    void *b = malloc(1000);
    void *top = sbrk(0);
    free(a);
    printf("  free(a): break moved? %s\n", sbrk(0) == top ? "no, a is a hole" : "yes");
    free(b);
    printf("  free(b): break moved by %td (only b; a's hole stays behind)\n",
           (char *)sbrk(0) - (char *)top);
}

static void demo_calloc(void) {
    printf("\n5. calloc zeroes reused memory\n");
    unsigned char *dirty = malloc(64);
    void *guard = malloc(16);
    memset(dirty, 0xAA, 64);
    free(dirty);
    unsigned char *z = calloc(16, 4);
    show("dirty (filled with 0xAA)", dirty);
    show("z = calloc(16, 4)", z);
    printf("  z[0] = 0x%02x, z[63] = 0x%02x\n", z[0], z[63]);
    free(z); free(guard);
}

static void demo_realloc(void) {
    printf("\n6. realloc: in place when it fits, moves and copies when it doesn't\n");
    char *s = malloc(10);
    strcpy(s, "jmalloc");
    void *guard = malloc(16);
    show("s = malloc(10)", s);
    s = realloc(s, 16);
    show("realloc(s, 16)", s);
    s = realloc(s, 500);
    show("realloc(s, 500)", s);
    printf("  contents survived: \"%s\"\n", s);
    free(s); free(guard);
}
