/* Core/Src/telemetry.c */
#include "telemetry.h"
#include "string.h"
#include <stdio.h>

static void MX_LPUART1_UART_Init(void);
void cli_print_const(const char *msg, uint16_t size);
void cli_print_common(char *msg);
//UART_HandleTypeDef hlpuart1;

static char buffer[64] = {0};
static int buffer_index = 0;
static uint32_t previous_timestamp = 0;
volatile RingBuffer_t rx_q = {0};

// static RingBuffer_t rx_q = {.head = 0, .tail = 0};

// Helper to send one byte
static void LPUART1_SendChar(uint8_t ch){
	// When until TXE in ISR is 1, so that we can transmit data
	while((LPUART1->ISR & USART_ISR_TXE) == 0U){}
		
	// Write character into hardware transmit register
		LPUART1->TDR = ch;
}

// Code to help push and pop from queue
bool RB_Push(volatile RingBuffer_t *rb, uint8_t ch){
	uint32_t next = (rb->head + 1U) & (64-1); // Basically retrieve the next index. & handles any potential overflows
	if (next== rb->tail){ // if the number reaches 64 it will overflow to become 0.
		return false;
	}
	
	rb->data[rb->head] = ch;
	rb->head = next;
	return true;
}

bool RB_Pop(volatile RingBuffer_t *rb, uint8_t* ch){
	// retrieve the oldest byte
	if (rb->head == rb->tail){ // if empty
		return false;
	}
	*ch = rb->data[rb->tail];
	rb->tail = (rb->tail + 1U) & (64-1); // the buffer becomes smaller
	return true;
}


void Telemetry_Init(void) {
	MX_LPUART1_UART_Init();
	previous_timestamp = HAL_GetTick();
	
	//char *msg = "Hello from Solar Tracker!\r\n";
	const char *msg = "\r\n\
              =======               \r\n\
         ====*%%%%%%%%*====         \r\n\
      ===#%%%###**####*==+*===      \r\n\
    ===*@%%%#*#***#%#%%%*+=++==     \r\n\
   ==+@%%%######%####%%%#+==+*==    \r\n\
  ==#@@@@%#%###++**###%@@%*+*@@+==  \r\n\
 ==#@@@@%#*%#+=***+##++==+++#%@@+== \r\n\
 ==*%#**+=+#*++++==+++==+==*#+#%#== \r\n\
 ==*%##**+=+=========+#%#%##==+#*=  \r\n\
 ==+%#+##*++=========#%%++=+=*#@+=  \r\n\
 ===%*=***+=========*#**++***#@%==  \r\n\
  ==*@@@@%@%==#@@%**%%*+#%%*+@@==   \r\n\
   ==*@#%#**#*#%%#%###+=+*@%%#==    \r\n\
    ===##*+===+*==+++=====+*#==     \r\n\
       ==+*=============+#*==       \r\n\
          ===++=======+====         \r\n\
              ========              \r\n\
     Hello from Solar Tracker!      \r\n\
     Type HELP to get Started      \r\n\
# ";
	cli_print_const(msg, strlen(msg));
}


void Telemetry_Update(void) {
	uint8_t ch;
	while(RB_Pop(&rx_q, &ch)){ // while buffer is not empty
		
		if (buffer_index < sizeof(buffer)-1 && ch != '\r'){
			buffer[buffer_index++] = ch;
		}
		
		// Echo the character back to hardware
		LPUART1_SendChar(ch);
		
		// If user press enter, add a new line
		if (ch == '\r'){
			
			LPUART1_SendChar('\n');
			
			if (strcmp(buffer, "RESET")==0 || strcmp(buffer, "STATUS")==0 || strcmp(buffer, "HELP")==0 ){
				// Send back all the thing user typed
				
				if (strcmp(buffer, "RESET")==0){
					HAL_NVIC_SystemReset();
				}else if (strcmp(buffer, "HELP")==0){
					const char CLI_HELP_MSG[] =
    "Smart Solar Energy Tracking & Low-Power Storage Manager\r\n"
    "\r\n"
    "positional arguments:\r\n"
    "  {STATUS,RESET,HELP}  available commands\r\n"
    "    STATUS        display MCU, solar tracking, and storage status\r\n"
    "    RESET         trigger an MCU system reset (HAL_NVIC_SystemReset)\r\n"
    "    HELP          show this help message and exit\r\n";
					cli_print_const(CLI_HELP_MSG, strlen(CLI_HELP_MSG));
				}else if (strcmp(buffer, "STATUS")==0){
					cli_print_common("CURRENT STATUS\r\n");
					
					state_status_update();
					cli_print_common("[Storm]            \r\n");
					cli_print_common("[Battery]          \r\n"); // replace with battery_status_update
					cli_print_common("[Azimuth Position] \r\n");
					cli_print_common("[Light Position]   \r\n");
				}
			}
			
			// New prompt
			LPUART1_SendChar('\r');
			LPUART1_SendChar('\n');
			LPUART1_SendChar('#');
			LPUART1_SendChar(' ');
			
			// Clear the buffer 
			memset(buffer, 0, sizeof(buffer));
			buffer_index = 0;
			
		}
		
	}
}

void cli_print_const(const char *msg, uint16_t size){
	for (int i = 0; i < size; i++){
		LPUART1_SendChar(msg[i]);
	}
}

void cli_print_common(char *msg){
	for (int i = 0; i < (uint16_t) strlen(msg); i++){
		LPUART1_SendChar(msg[i]);
	}
}


/**
  * @brief LPUART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPUART1_UART_Init(void)
{
    // Step 1: Power & Clock Setup
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;           // Enable Power interface clock
    PWR->CR2      |= PWR_CR2_IOSV;                 // CRITICAL: Unlock VDDIO2 power for Port G!
    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOGEN;          // Enable Clock for Port G
    RCC->APB1ENR2 |= RCC_APB1ENR2_LPUART1EN;       // Enable Clock for LPUART1

    // Step 2: Configure PG7 (TX) and PG8 (RX) as Alternate Function 8 (AF8)
    GPIOG->MODER  &= ~((3U << 14U) | (3U << 16U)); // Clear mode bits
    GPIOG->MODER  |=  ((2U << 14U) | (2U << 16U)); // Set Alternate Function mode
    GPIOG->AFR[0] &= ~(0xFU << 28U);
    GPIOG->AFR[0] |=  (8U << 28U);                 // PG7 -> AF8 (LPUART1_TX)
    GPIOG->AFR[1] &= ~(0xFU << 0U);
    GPIOG->AFR[1] |=  (8U << 0U);                  // PG8 -> AF8 (LPUART1_RX)

    // Step 3: Configure Baud Rate and Enable LPUART1
    LPUART1->CR1 = 0U;                             // Disable LPUART1
    LPUART1->CR2 = 0U;
    LPUART1->CR3 = 0U;
    // 256 * 110 MHz / 115200 = 244444
		LPUART1->BRR = 244444U;	                     
    LPUART1->CR1 |= (USART_CR1_TE | USART_CR1_RE | USART_CR1_UE); // Enable TX, RX, UART
			
		// Enable interrupts from LPUART1
		LPUART1->CR1 |= USART_CR1_RXNEIE; // Trigger interrupt when RX is not empty
		LPUART1->CR3 |= USART_CR3_EIE; // Trigger interrupt on hardware failure
		
		NVIC_SetPriority(LPUART1_IRQn, 1U); // set highest priority interrupt
		NVIC_EnableIRQ(LPUART1_IRQn); // Enable interrupt
}
