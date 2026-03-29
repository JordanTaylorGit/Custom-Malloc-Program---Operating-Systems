#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define ALIGN4(s)         (((((s) - 1) >> 2) << 2) + 4)
#define BLOCK_DATA(b)     ((b) + 1)
#define BLOCK_HEADER(ptr) ((struct _block *)(ptr) - 1)

static int atexit_registered = 0;
static int num_mallocs       = 0;
static int num_frees         = 0;
static int num_reuses        = 0;
static int num_grows         = 0;
static int num_splits        = 0;
static int num_coalesces     = 0;
static int num_blocks        = 0;
static int num_requested     = 0;
static int max_heap          = 0;

/*
 *  \brief printStatistics
 *
 *  \param none
 *
 *  Prints the heap statistics upon process exit.  Registered
 *  via atexit()
 *
 *  \return none
 */
void printStatistics( void ) //is it printing one extra malloc, grow, and block because of the header? do we need to account for this?
{
  printf("\nheap management statistics\n");
  printf("mallocs:\t%d\n", num_mallocs );
  printf("frees:\t\t%d\n", num_frees );
  printf("reuses:\t\t%d\n", num_reuses );
  printf("grows:\t\t%d\n", num_grows );
  printf("splits:\t\t%d\n", num_splits );
  printf("coalesces:\t%d\n", num_coalesces );
  printf("blocks:\t\t%d\n", num_blocks );
  printf("requested:\t%d\n", num_requested );
  printf("max heap:\t%d\n", max_heap );
}

struct _block 
{
   size_t  size;         /* Size of the allocated _block of memory in bytes     */
   struct _block *next;  /* Pointer to the next _block of allocated memory      */
   bool   free;          /* Is this _block free?                                */
   char   padding[3];    /* Padding: IENTRTMzMjAgU3jMDEED                       */
};


struct _block *heapList = NULL; /* Free list to track the _blocks available */
struct _block *nextFit = NULL;

/*
 * \brief findFreeBlock
 *
 * \param last pointer to the linked list of free _blocks
 * \param size size of the _block needed in bytes 
 *
 * \return a _block that fits the request or NULL if no free _block matches
 */
struct _block *findFreeBlock(struct _block **last, size_t size) 
{
   struct _block *curr = heapList;

#if defined FIT && FIT == 0
   /* First fit */
   //
   // While we haven't run off the end of the linked list and
   // while the current node we point to isn't free or isn't big enough
   // then continue to iterate over the list.  This loop ends either
   // with curr pointing to NULL, meaning we've run to the end of the list
   // without finding a node or it ends pointing to a free node that has enough
   // space for the request.
   while (curr && !(curr->free && curr->size >= size)) 
   {
      *last = curr;
      curr  = curr->next;
   }
#endif

#if defined BEST && BEST == 0
   /* Best fit */
   // While we haven't run off the end of the linked list look
   // at current node and check if is free and it is big enough to fit
   // and also check to see if the size is less then the current value
   // of the best fit. If it meets all conditions store the current size
   // into the new best fit size and save the current pointer to best pointer.
   // After itterating through entire list update current with with the found
   // best pointer to be returned at end of findFreeBlock. If there was not a
   // best fit best will store NULL in curr therefore returning NULL.
   struct _block *best = NULL;
   size_t bestFitSize = SIZE_MAX;
   while(curr)
   {
      if( curr -> free && (curr -> size >= size) && (curr -> size < bestFitSize))
      {
         bestFitSize = curr -> size;
         best = curr;
      }
      *last = curr;
      curr = curr->next;
   }
   curr = best;
#endif

#if defined WORST && WORST == 0
   /* worst fit */
   // While we haven't run off the end of the linked list look
   // at current node and check if is free and it is big enough to fit
   // and also check to see if the size is more then the current value
   // of the worst fit. If it meets all conditions store the current size
   // into the new worst fit size and save the current pointer to worst pointer.
   // After itterating through entire list update current with with the found
   // worst pointer to be returned at end of findFreeBlock. If there was not a
   // worst fit worst will store NULL in curr therefore returning NULL.
   struct _block *worst = NULL;
   size_t worstFitSize = 0;
   while(curr)
   {
      if( curr -> free && (curr -> size >= size) && (curr -> size > worstFitSize))
      {
         worstFitSize = curr -> size;
         worst = curr;
      }
      *last = curr;
      curr = curr->next;
   }
   curr = worst;
#endif

#if defined NEXT && NEXT == 0
   /* next fit */
   // Performs a modified first fit that looks for the
   // first free and big enough spot but also retains that
   // location as the next starting location. This makes a
   // rotating pivot location based off the nextFit
   // if nextFit == NULL this means either this is the first check
   // or there wasn't a spot on heap last check, in which case
   // perform the same algorithm as first fit.
   if(nextFit == NULL)
   {
      while (curr && !(curr->free && curr->size >= size)) 
      {
         *last = curr;
         curr  = curr->next;
      }
      //If a valid location is found store it as nextFit if
      //it couldn't find a valid location curr will == NULL
      //therefore nextFit will be NULL for next findFreeBlock
      nextFit = curr;
   }
   else
   {
      //Set curr equal to nextFit as new start point
      curr = nextFit;
      //Look from last known nextFit to the end of the heap
      //if curr is free and big enough to fit size will stop
      //looking and keep valid current pointer
      while (curr && !(curr->free && curr->size >= size)) 
      {
         *last = curr;
         curr  = curr->next;
      }

      //If curr == NULL then couldn't find a free spot from curr - NULL
      if(curr == NULL)
      {
         //Set curr to the start of the heapList
         curr = heapList;
         //Look from start of the heapList all the way up to nextFit
         while ((curr != nextFit) && !(curr->free && curr->size >= size)) 
         {
            *last = curr;
            curr  = curr->next;
         }

         //After starting from the start of the heap if curr ==
         //nextFit we checked all spots from start - next and could not
         //find a space to fit, therefore we must growHeap so set curr 
         // == NULL so findFreeBlock returns NULL
         if(curr == nextFit)
         {
            curr = NULL;
         }
         else
         {
            //If curr != NULL a valid spot was found prior to nextFit
            nextFit = curr;
         }
      }
      else
      {
         //Valid location found prior to end
         nextFit = curr;
      }
   }
#endif

   return curr;
}

/*
 * \brief growheap
 *
 * Given a requested size of memory, use sbrk() to dynamically 
 * increase the data segment of the calling process.  Updates
 * the free list with the newly allocated memory.
 *
 * \param last tail of the free _block list
 * \param size size in bytes to request from the OS
 *
 * \return returns the newly allocated _block of NULL if failed
 */
struct _block *growHeap(struct _block *last, size_t size) 
{
   //printf("I have to grow\n");
   /* Request more space from OS */
   struct _block *curr = (struct _block *)sbrk(0);
   struct _block *prev = (struct _block *)sbrk(sizeof(struct _block) + size);

   assert(curr == prev);

   /* OS allocation failed */
   if (curr == (struct _block *)-1) 
   {
      return NULL;
   }

   /* Update heapList if not set */
   if (heapList == NULL) 
   {
      heapList = curr;
   }

   /* Attach new _block to previous _block */
   if (last) 
   {
      last->next = curr;
   }

   /* Update _block metadata:
      Set the size of the new block and initialize the new block to "free".
      Set its next pointer to NULL since it's now the tail of the linked list.
   */
   curr->size = size;
   curr->next = NULL;
   curr->free = false;

   //Increment statistic values to be printed
   max_heap += size;
   num_grows ++;
   num_blocks ++;

   return curr;
}

/*
 * \brief malloc
 *
 * finds a free _block of heap memory for the calling process.
 * if there is no free _block that satisfies the request then grows the 
 * heap and returns a new _block
 *
 * \param size size of the requested memory in bytes
 *
 * \return returns the requested memory allocation to the calling process 
 * or NULL if failed
 */
void *malloc(size_t size) 
{

   if( atexit_registered == 0 )
   {
      atexit_registered = 1;
      atexit( printStatistics );
   }

   /* Align to multiple of 4 */
   size = ALIGN4(size);

   /* Handle 0 size */
   if (size == 0) 
   {
      return NULL;
   }
   
   /* Look for free _block.  If a free block isn't found then we need to grow our heap. */

   struct _block *last = heapList;
   struct _block *next = findFreeBlock(&last, size);

   //Check that the value of next is not NULL and that the size is large enough for requested size
   if( next && (next -> size >= size))
   {
      //Check to see if the size of next is large enough that it could be split into two blocks of memory
      if( next && ((next->size - size) >= sizeof(struct _block)+4))
      {
         //Create a pointer to a block structure for the split second block
         struct _block *split_block = (struct _block*)((char*)next + size);

         //Store the next pointer to next's previous next value so linked list integrity
         //is maintained. Update free of the new split block as true. Set the size of the
         //new split block to be the remainder of the original size minus the requested
         //size and minus the size needed for the new block header
         split_block -> size = (next -> size - size - sizeof(struct _block));
         split_block -> free = true;
         split_block -> next = next -> next;
         //Increment the statistic values of a split being performed
         //and that blocks have increased by 1
         num_splits ++;
         num_blocks ++;

         //Update the first block of the split with the size and
         //point next to the second block of the split. Set free
         //flag to false and increment reuses by 1
         next -> size = size;
         next -> free = false;
         next -> next = split_block;
         num_reuses ++;       
      }
      else
      {
         //The found free block is not big enough to split instead
         //just store size into found block and update free flag to false
         next->size = size;
         next->free = false;
         //Increment number of reuses by 1
         num_reuses ++;
      }
   }

   /* Could not find free _block, so grow heap */
   if (next == NULL) 
   {
      next = growHeap(last, size);
   }

   /* Could not find free _block or grow heap, so just return NULL */
   if (next == NULL) 
   {
      return NULL;
   }
   
   /* Mark _block as in use */
   next->free = false;
   //Increment number of mallocs by 1 and add size to value of requested size
   num_mallocs ++;
   num_requested += next -> size;

   /* Return data address associated with _block to the user */
   return BLOCK_DATA(next);
}

/*
 * \brief free
 *
 * frees the memory _block pointed to by pointer. if the _block is adjacent
 * to another _block then coalesces (combines) them
 *
 * \param ptr the heap memory to free
 *
 * \return none
 */
void free(void *ptr) 
{
   if (ptr == NULL) 
   {
      return;
   }

   /* Make _block as free */
   struct _block *curr = BLOCK_HEADER(ptr);
   if(curr->free)
   {
      return;
   }
   assert(curr->free == 0);
   curr->free = true;
   //Increment number of frees by 1
   num_frees ++;

   //After having performed free set curr to the start of the
   //heapList, then run through the heap checking both curr and
   //curr's next value to see if there are two consecutive free blocks
   curr = heapList;
   while (curr && (curr -> next != NULL)) 
   {
      //Is both current and the next block flagged as free
      if((curr -> free) && (curr->next->free))
      {
         //add the two free blocks sizes together and set next for
         //the current block to that of its next next block to maintain
         //list integrity
         curr -> size += curr -> next -> size;
         curr -> next = curr -> next -> next;
         //Increment the number of coalesces by 1 but also decrement
         //the number of blocks by 1 as two free are now 1 free
         num_coalesces ++;
         num_blocks --;
      }
      
      
      curr = curr -> next;
      
   }
}

void *calloc( size_t nmemb, size_t size )
{
   //Create total variable to keep track of total size_t
   size_t total = nmemb * size;
   
   //Call malloc with the new updated totall and keep track of the ptr to block
   void *ptr = malloc(total);

   if(ptr == NULL)
   {
      return NULL;
   }

   //Using memset and the stored ptr set all bytes to 0
   memset(ptr, 0, total);

   return ptr;
}

void *realloc( void *ptr, size_t size )
{
   //If given a pointer and size = 0, realloc is treated as free
   if(ptr && size == 0)
   {
      free(ptr);
      return NULL;
   }

   //If not given a pointer to realloc, treat as initial malloc
   if(ptr == NULL)
   {
      return malloc(size);
   }

   //Create a new block for the realloc_Block and make sure its the header of the block
   struct _block *realloc_Block = BLOCK_HEADER(ptr);
   int old_Size = realloc_Block -> size;
   
   //If the original size is equal to size given just return the pointer
   if(realloc_Block && old_Size == size)
   {
      return ptr;
   }

   //Else using the newly created block call malloc with new size
   realloc_Block = malloc(size);
   
   //If malloc failed return NULL
   if(realloc_Block == NULL)
   {
      return NULL;
   }

   //Using memcpy copy over all the memory from the original pointer
   //to the newly malloced realloc_Block only copying over the size
   //of the original pointer
   memcpy(realloc_Block, ptr, old_Size);

   //After copying memory, free the old pointer and return pointer to new realloc_block
   free(ptr);
   return realloc_Block;
}



/* vim: IENTRTMzMjAgU3ByaW5nIDIwM002= ----------------------------------------*/
/* vim: set expandtab sts=3 sw=3 ts=6 ft=cpp: --------------------------------*/
