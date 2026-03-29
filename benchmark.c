#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#define MAX_ALLOCATIONS 1000

/* Performs a small allocation test of size 16 bytes
// by calling malloc 1000 times as defined by MAX_ALLOCATIONS
// then subsequently frees up the memory
*/
void small_allocation_test()
{
    char * ptr_array[MAX_ALLOCATIONS];

    for(int i = 0; i < MAX_ALLOCATIONS; i++)
    {
        ptr_array[i] = malloc(16);
    }

    for(int i = 0; i < MAX_ALLOCATIONS; i ++)
    {
        free(ptr_array[i]);
    }
}

/* Performs a large allocation test of size 1mb calculated as
// 1024 bytes * 1024 bytes 1000 times then frees up the memory
*/
void large_allocation_test()
{
    char * ptr_array[MAX_ALLOCATIONS];

    for(int i = 0; i < MAX_ALLOCATIONS; i++)
    {
        ptr_array[i] = malloc(1024 * 1024);
    }

    for(int i = 0; i < MAX_ALLOCATIONS; i ++)
    {
        free(ptr_array[i]);
    }
}

/* Performs a mixed allocation test of size 16bytes or 1mb 1000
// times by using rand() to generate a 0 or 1 and set size to 16
// or 1mb accordingly, then frees up the memory
*/
void mixed_allocation_test()
{
    char * ptr_array[MAX_ALLOCATIONS];
    srand(time(NULL));

    for(int i = 0; i < MAX_ALLOCATIONS; i++)
    {
        size_t size = (rand() % 2 == 0) ? 16 : 1024 * 1024;
        ptr_array[i] = malloc(size);
    }

    for(int i = 0; i < MAX_ALLOCATIONS; i ++)
    {
        free(ptr_array[i]);
    }
}

/* Performs a random allocation test of size 16bytes by using
// rand() to generate a 0 or 1 to determine if operation will
// malloc or free.
*/
void random_allocation_test()
{
    char * ptr_array[MAX_ALLOCATIONS];
    int count = 0;
    srand(time(NULL));

    for(int i = 0; i < MAX_ALLOCATIONS; i++)
    {
        int opperation = rand() % 2;

        if(opperation == 0)
        {
            ptr_array[count] = malloc(16);
            count++;
        }
        else if(opperation == 1 && count > 0)
        {
            //generate a random index based off known malloc count
            int index = rand() % count;
            free(ptr_array[index]);
            //move last pointer to freed index and decrement count
            ptr_array[index] = ptr_array[count - 1];
            count --;
        }

    }
}

int main()
{
    //Initialize clock_t variables and double used in timing of performance
    clock_t start, end, start2, end2;
    double cpu_time_used;

    printf("Running benchmark test\n");

    /* Suites of test allocations to be ran
    // Starts clock at start of benchmarking and
    // ends clock at end of benchmarking for overall
    // runtime. Starts clock2 prior to each allocation
    // test and ends clock2 immediately after for
    // individual allocation test timings. Call to each
    // allocation test to be performed one at a time.
    */
    start = clock();
    start2 = clock();
    small_allocation_test();
    end2 = clock();
    cpu_time_used = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
    printf("Small allocation runtime: %f seconds\n", cpu_time_used);
    
    start2 = clock();
    large_allocation_test();
    end2 = clock();
    cpu_time_used = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
    printf("Large allocation runtime: %f seconds\n", cpu_time_used);
    
    start2 = clock();
    mixed_allocation_test();
    end2 = clock();
    cpu_time_used = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
    printf("Mixed allocation runtime: %f seconds\n", cpu_time_used);

    start2 = clock();
    random_allocation_test();
    end2 = clock();
    cpu_time_used = ((double) (end2 - start2)) / CLOCKS_PER_SEC;
    printf("Mixed allocation runtime: %f seconds\n", cpu_time_used);
    
    /*End of test suites calculate and print overall runtime*/
    end = clock();
    cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;
    printf("Overal runtime: %f seconds\n", cpu_time_used);
    return 0;
}
