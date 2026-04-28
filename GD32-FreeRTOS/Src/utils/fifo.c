#include <stdio.h>
#include <stdlib.h>
#include "fifo.h"


void InitQueue(queue* q)
{
    q->front = 0;
    q->rear = 0;
}

int IsFullQueue(queue* q)
{
    if((q->rear+1) % LEN_QEU == q->front)
    {
        return 1;
    }

    return 0;
}

int IsEmptyQueue(queue* q)
{
    if(q->front == q->rear)
    {
        return 1;
    }

    return 0;
}

int EnQueue(queue* q, float data)
{
    if(IsFullQueue(q))
    {
        q->front = (q->front+1)%LEN_QEU;
    }
    else
    {
        q->data[q->rear] = data;
        q->rear = (q->rear+1)%LEN_QEU;
    }

    return 0;
}

float DeQueue(queue* q)
{
    float val;

    if(IsEmptyQueue(q))
    {
        return 0;
    }

    val = q->data[q->front];
    q->front = (q->front+1)%LEN_QEU;

    return val;
}

