// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "proc.h"
void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;


extern struct cpu cpus[NCPU];
void
kinit()
{
//  initlock(&kmem.lock, "kmem");
//  freerange(end, (void*)PHYSTOP);

	for (int i = 0; i < NCPU; ++i) {
		initlock(&cpus[i].kmem_lock, "kmem");
	}
	
  freerange(end, (void*)PHYSTOP);
	//printf("max page: %d\n", ((void *)PHYSTOP - (void *)end) / PGSIZE);
}

void
freerange(void *pa_start, void *pa_end)
{
	//push_off();
//	int id = cpuid();
//	struct cpu * c = &cpus[id];
	struct cpu * c = mycpu();
	//acquire(&c->kmem_lock);
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE) {
		 //kfree(p);
		 struct run * r;
		 r = (struct run *)p;
		 r->next = c->freelist;
		 c->freelist = r;		 
	}
	//release(&c->kmem_lock);
	//pop_off();
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

	//push_off();
	struct cpu * c = mycpu();
	//acquire(&c->kmem_lock);

  struct run *r;

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

//  acquire(&kmem.lock);
//  r->next = kmem.freelist;
//  kmem.freelist = r;
//  release(&kmem.lock);

	r->next = c->freelist;
	c->freelist = r;

	//release(&c->kmem_lock);
	//pop_off();
//	printf("kfree\n");
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{	
	//push_off();
	struct cpu * c = mycpu();
	acquire(&c->kmem_lock);

  struct run *r;

//  acquire(&kmem.lock);
//  r = kmem.freelist;
//  if(r)
//    kmem.freelist = r->next;
//  release(&kmem.lock);
//
//  if(r)
//    memset((char*)r, 5, PGSIZE); // fill with junk
	//intr_off();

//	struct cpu * c = &cpus[id];

	r = c->freelist;

	if (!r) {
		push_off();
		for (int i = 0; i < NCPU; i++) {

			if (&cpus[i] == c) continue;
			

			acquire(&cpus[i].kmem_lock);
			if (cpus[i].freelist) {
				r = cpus[i].freelist;
				cpus[i].freelist = r->next;
				release(&cpus[i].kmem_lock);
				break;			
			}
			release(&cpus[i].kmem_lock);
		}
		pop_off();	
	} else {
		//printf("kalloc %d\n", c - cpus);
		//r = c->freelist;
		c->freelist = r->next;
	}
	release(&c->kmem_lock);

	//pop_off();
	//intr_on();
	
	if (r)
		memset((char *)r, 5, PGSIZE);
	
  return (void*)r;
}
