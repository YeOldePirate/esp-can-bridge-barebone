void espnow_init(void);

typedef struct __attribute__((packed)) {
    uint32_t can_id;     // 11-bit or 29-bit
    uint8_t  dlc;        // 0..8
    uint8_t  data[8];
    uint8_t  flags;      // bit0 = EXT, bit1 = RTR
    uint8_t  origin;     // node ID (loop prevention)
    uint16_t seq;        // sequence counter
} espnow_can_frame_t;

extern QueueHandle_t vcan_rx_queue;

void SendVcanFrame(uint32_t can_id, uint8_t dlc, uint8_t *data);