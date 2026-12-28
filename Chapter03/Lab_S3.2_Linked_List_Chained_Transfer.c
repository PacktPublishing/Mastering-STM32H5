/* --- Listing 1 --- */
/* USER CODE BEGIN PV */
#define BUF_A_SIZE 64
#define BUF_B_SIZE 64
uint32_t src_A[BUF_A_SIZE], dst_A[BUF_A_SIZE];
uint32_t src_B[BUF_B_SIZE], dst_B[BUF_B_SIZE];
volatile uint8_t ll_complete = 0;
volatile uint8_t ll_started = 0;
DMA_NodeTypeDef ll_node_A, ll_node_B;
DMA_NodeConfTypeDef ll_cfg;
DMA_QListTypeDef ll_queue;
/* USER CODE END PV */
/* USER CODE BEGIN 2 */
/* Initialize source buffers */
for (uint32_t i = 0; i < BUF_A_SIZE; i++)
src_A[i] = 0xAAAA0000 | i;
for (uint32_t i = 0; i < BUF_B_SIZE; i++)
src_B[i] = 0xBBBB0000 | i;
memset(dst_A, 0, sizeof(dst_A));
memset(dst_B, 0, sizeof(dst_B));
/* Configure node A */
memset(&ll_cfg, 0, sizeof(ll_cfg));
ll_cfg.NodeType = DMA_GPDMA_LINEAR_NODE;
ll_cfg.Init.Request = DMA_REQUEST_SW;
ll_cfg.Init.BlkHWRequest = DMA_BREQ_SINGLE_BURST;
ll_cfg.Init.Direction = DMA_MEMORY_TO_MEMORY;
ll_cfg.Init.SrcInc = DMA_SINC_INCREMENTED;
ll_cfg.Init.DestInc = DMA_DINC_INCREMENTED;
ll_cfg.Init.SrcDataWidth = DMA_SRC_DATAWIDTH_WORD;
ll_cfg.Init.DestDataWidth = DMA_DEST_DATAWIDTH_WORD;
ll_cfg.SrcAddress = (uint32_t)src_A;
ll_cfg.DstAddress = (uint32_t)dst_A;
ll_cfg.DataSize = BUF_A_SIZE * sizeof(uint32_t);
HAL_DMAEx_List_BuildNode(&ll_cfg, &ll_node_A);
/* Configure node B (same settings, different buffers) */
ll_cfg.SrcAddress = (uint32_t)src_B;
ll_cfg.DstAddress = (uint32_t)dst_B;
ll_cfg.DataSize = BUF_B_SIZE * sizeof(uint32_t);
HAL_DMAEx_List_BuildNode(&ll_cfg, &ll_node_B);
/* Build the queue: A → B */
HAL_DMAEx_List_InsertNode_Tail(&ll_queue, &ll_node_A);
HAL_DMAEx_List_InsertNode_Tail(&ll_queue, &ll_node_B);
/* USER CODE END 2 */

/* --- Listing 2 --- */
/* After S3.1 passes -- re-init channel for linked-list mode */
if (pass && !ll_started)
{
    HAL_DMA_DeInit(&handle_GPDMA1_Channel0);
    handle_GPDMA1_Channel0.Init.Mode = DMA_LINKEDLIST;
    HAL_DMA_Init(&handle_GPDMA1_Channel0);
    HAL_DMAEx_List_LinkQ(&handle_GPDMA1_Channel0, &ll_queue);
    HAL_DMA_RegisterCallback(&handle_GPDMA1_Channel0,
    HAL_DMA_XFER_CPLT_CB_ID, HAL_DMA_XferCpltCallback);
    HAL_DMAEx_List_Start_IT(&handle_GPDMA1_Channel0);
    ll_started = 1;
}
