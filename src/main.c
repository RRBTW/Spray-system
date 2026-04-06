/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "motor.h"
#include "pump_ac.h"
#include "valve.h"
#include "level.h"
#include "flowmeter.h"
#include "analog_sensors.h"
#include "mpu5060.h"
#include <stdio.h>
#include <string.h>

#include "usbd_cdc_if.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim4;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

MPU6050_t myMPU; // Оставляем это имя, чтобы дашборд не сломался
uint8_t mpu_ok = 0; // Наш флаг готовности датчика

uint32_t timer_telemetry = 0;
uint32_t timer_safety = 0;
uint32_t timer_logic = 0;
uint32_t timer_led = 0;

uint8_t uart_rx_buffer[1];

// Состояние системы (по умолчанию - Ожидание)
SystemState_t currentState = STATE_IDLE;

volatile uint8_t i2c_found_devices[128];
volatile uint8_t i2c_found_count = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM4_Init(void);
static void MX_I2C1_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

void LIS_Write(uint8_t reg, uint8_t val) {
	uint8_t addr = reg & 0x7F; // Бит 7 = 0 для записи
	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &addr, 1, 10);
	HAL_SPI_Transmit(&hspi1, &val, 1, 10);
	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);
}

uint8_t LIS_Read(uint8_t reg) {
	uint8_t addr = reg | 0x80; // Бит 7 = 1 для чтения
	uint8_t val = 0;
	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &addr, 1, 10);
	HAL_SPI_Receive(&hspi1, &val, 1, 10);
	HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);
	return val;
}

void LIS_Init(void) {
	HAL_Delay(100); // Ждем стабилизации питания
	uint8_t id = LIS_Read(0x0F); // WHO_AM_I

	// 0x3F - LIS3DSH, 0x3B - LIS302DL
	if (id == 0x3F || id == 0x3B) {
		LIS_Write(0x20, 0x67); // 100Hz, включить X,Y,Z (для LIS3DSH)
		if (id == 0x3B)
			LIS_Write(0x20, 0x47); // Для старой версии
		mpu_ok = 1;
	} else {
		mpu_ok = 0;
	}
}

void LIS_Get_Data(void) {
	// Читаем 16-битные данные для LIS3DSH
	int16_t x = (int16_t) ((LIS_Read(0x29) << 8) | LIS_Read(0x28));
	int16_t y = (int16_t) ((LIS_Read(0x2B) << 8) | LIS_Read(0x2A));
	int16_t z = (int16_t) ((LIS_Read(0x2D) << 8) | LIS_Read(0x2C));

	// Масштабируем в 'g'
	myMPU.Ax = (float) x * 0.061f / 1000.0f;
	myMPU.Ay = (float) y * 0.061f / 1000.0f;
	myMPU.Az = (float) z * 0.061f / 1000.0f;
}

void ProcessCommand(uint8_t cmd);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

int __io_putchar(int ch) {
	uint8_t c8 = (uint8_t) ch;
	int timeout = 1000;
	while (CDC_Transmit_FS(&c8, 1) == USBD_BUSY && timeout > 0) {
		timeout--;
	}
	return ch;
}

#include <stdio.h>

/* void I2C_Scan_bus(void) {
 uint8_t address;
 HAL_StatusTypeDef status;
 i2c_found_count = 0;
 for (address = 1; address < 128; address++) {
 status = HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t) address, 1, 5);
 if (status == HAL_OK) {
 i2c_found_devices[i2c_found_count] = address;
 i2c_found_count++;
 }
 }*/

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM4_Init();
  MX_I2C1_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  MX_USB_DEVICE_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

	// Запускаем 4 канала ШИМ на TIM4
	HAL_Delay(1000);
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);

	LIS_Init(); // Пробуем запустить встроенный (если он есть)

	Motor_Init();
	Sensors_Init();
	FlowMeter_Init();
//	MPU6050_Init(&hi2c1);

	PumpAC_Stop(); // На всякий случай выключаем насос при старте
	Valve_AllClose();

	// Говорим процессору: "Как только придет 1 байт по UART1 - вызови прерывание"
	HAL_UART_Receive_IT(&huart1, uart_rx_buffer, 1);


	// ТЕСТ: мигаем клапаном 2 три раза при старте
	for (int i = 0; i < 3; i++) {
	    Valve_2_Set(1);
	    HAL_Delay(300);
	    Valve_2_Set(0);
	    HAL_Delay(300);

	    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_SET);
	    HAL_Delay(300);
	    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_RESET);
	    HAL_Delay(300);
	}

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1)
	{
		static SystemState_t prevState = STATE_ERROR;

		// 1. ПЕРВЫМ ДЕЛОМ получаем текущее время
		uint32_t now = HAL_GetTick();

		// 2. ЗАДАЧА 0: МИГАНИЕ СВЕТОДИОДОМ (Индикатор жизни прошивки)
		if (now - timer_led >= 500) {
			timer_led = now;
			HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_15);
		}

		// ЗАДАЧА 1: БЕЗОПАСНОСТЬ (каждые 20 мс)
		if (now - timer_safety >= 20) {
			timer_safety = now;

			float pressure = Get_Pressure_Bar(); // давление
//	          float current_L = Get_Current_Left(); //датчик тока
//	          float current_R = Get_Current_Right(); //датчик тока
//
			if (pressure > 200.5f) {
//	        	  HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_14); // Пин светодиода (обычно зеленый на этой плате)
//	        	  HAL_Delay(200);
				currentState = STATE_ERROR;
//	              PumpAC_Stop();
//	              Valve_AllClose();
				Motor_SetSpeeds(0, 0);
	          }
		}

			// ЗАДАЧА 2: ЛОГИКА УПРАВЛЕНИЯ (каждые 200 мс)
			if (now - timer_logic >= 200) {
				timer_logic = now;

				uint8_t state_changed = (currentState != prevState);
				prevState = currentState;

				switch (currentState) {

					case STATE_IDLE:
				            // Выполняем ТОЛЬКО при первом входе в IDLE
				            if (state_changed) {
	//			                PumpAC_Stop();
				                Motor_SetSpeeds(0, 0);
				                Valve_AllClose();
				            }
				            break;

					case STATE_FILLING:
					        // Выполняем ТОЛЬКО при первом входе в FILLING
					        if (state_changed) {
					            Valve_AllOpen();
					            PumpAC_Start();
					            Motor_SetSpeeds(0, 0);
					            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
					            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);
					        }
					        break;

//	            	  static uint32_t filling_entry = 0;
//	                  static uint8_t filling_init = 0;
//
//	                  if (!filling_init) {
//	                      Valve_AllOpen();
//	                      filling_entry = HAL_GetTick();
//	                      filling_init = 1;
//	                  }
//	                  if (HAL_GetTick() - filling_entry >= 300) {
//	                      PumpAC_Start();
//	                  }
//	                  if (Level_IsFull() == 1) {
//	                      currentState = STATE_IDLE;
//	                      filling_init = 0;
//	                  }
//	                  break;


					case STATE_DISPENSING:
					        // Выполняем ТОЛЬКО при первом входе в DISPENSING
					        if (state_changed) {
					            Valve_AllOpen();
					            Motor_SetSpeeds(600, 600);
					            PumpAC_Stop();
					        }
					        break;

					case STATE_ERROR:
					        if (state_changed) {
					            PumpAC_Stop();
					            Valve_AllClose();
					            Motor_SetSpeeds(0, 0);
					        }
					        break;

					default:
					break;
				}
			}

				// ЗАДАЧА 3: ТЕЛЕМЕТРИЯ (каждые 100 мс для плавности дашборда)
				if (now - timer_telemetry >= 100) {
					timer_telemetry = now;

					if (mpu_ok) {
						LIS_Get_Data(); // Считываем встроенный датчик
					} else {
						// Если датчика нет, шлем 0, чтобы дашборд не ломался
						myMPU.Ax = 0;
						myMPU.Ay = 0;
						myMPU.Az = 1.0f;
					}

					float p = Get_Pressure_Bar();
					float aL = Get_Current_Left();
					float aR = Get_Current_Right();
					float flow = FlowMeter_GetRate();
					float liters = FlowMeter_GetLiters();
					uint8_t level = Level_IsFull();

					char msg[256];
					int len =
							sprintf(msg,
									"{\"p\":%.2f,\"f\":%.2f,\"l\":%.3f,\"il\":%.2f,\"ir\":%.2f,\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f,\"gx\":0,\"gy\":0,\"gz\":0,\"lv\":%d,\"st\":%d}\n",
									p, flow, liters, aL, aR, myMPU.Ax, myMPU.Ay,
									myMPU.Az, (int) level, (int) currentState);

					CDC_Transmit_FS((uint8_t*) msg, len);
				}
		}
	}


    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

  /* USER CODE END 3 */


/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 3;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_HIGH;
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 83;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 65535;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_3, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, VALVE_2_Pin|VALVE_1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(RELAY1_GPIO_Port, RELAY1_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, RELAY_PUMP_AC_Pin|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : LEVEL_SENSOR_Pin */
  GPIO_InitStruct.Pin = LEVEL_SENSOR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(LEVEL_SENSOR_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PE3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : VALVE_2_Pin VALVE_1_Pin */
  GPIO_InitStruct.Pin = VALVE_2_Pin|VALVE_1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : RELAY1_Pin */
  GPIO_InitStruct.Pin = RELAY1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(RELAY1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : RELAY_PUMP_AC_Pin PD13 PD14 PD15 */
  GPIO_InitStruct.Pin = RELAY_PUMP_AC_Pin|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 6, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

		/* USER CODE BEGIN 4 */

// 1. Создаем общую функцию для обработки букв
		void ProcessCommand(uint8_t cmd) {

			if (cmd != 'W' && cmd != 'X' && cmd != 'P' && cmd != 'R' &&
			        cmd != '1' && cmd != '2' && cmd != 'A' && cmd != 'S') {
			        return;  // неизвестный байт — игнорируем
			}

			// ДИАГНОСТИКА: включим красный светодиод PD14 на мгновение
			HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);

			if (cmd == 'W') {
				currentState = STATE_DISPENSING;
			} else if (cmd == 'X') {
				currentState = STATE_IDLE;
			} else if (cmd == 'P') {
				HAL_GPIO_TogglePin(RELAY_PUMP_AC_GPIO_Port, RELAY_PUMP_AC_Pin);
			} else if (cmd == 'R') {
				currentState = STATE_IDLE;
			} else if (cmd == '1') {
				Valve_1_Set(1);
				Valve_2_Set(0);
			} else if (cmd == '2') {
				Valve_1_Set(0);
				Valve_2_Set(1);
			} else if (cmd == 'A') {
				Valve_AllOpen();
			} else if (cmd == 'S') {
				Valve_AllClose();
			}

			// Гасим светодиод
			for (int i = 0; i < 50000; i++) {
				__NOP();
			}
			HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
		}

// 2. Оставляем твой колбэк UART, но теперь он просто вызывает общую функцию
		void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
			if (huart->Instance == USART1) {
				ProcessCommand(uart_rx_buffer[0]);
				HAL_UART_Receive_IT(&huart1, uart_rx_buffer, 1);
			}
		}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
			/* User can add his own implementation to report the HAL error return state */
			__disable_irq();
			while (1) {
			}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
