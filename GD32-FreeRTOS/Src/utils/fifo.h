#define LEN_QEU     20

typedef struct queue_arr
{
    float data[LEN_QEU];
    int  front;
    int  rear;
} queue;

void InitQueue(queue* q);
int  IsFullQueue(queue* q);
int  IsEmptyQueue(queue* q);
int  EnQueue(queue* q, float data);
float DeQueue(queue* q);
