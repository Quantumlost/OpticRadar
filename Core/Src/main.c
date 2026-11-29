/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "stm32f103xb.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_def.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_i2c.h"
#include "stm32f1xx_hal_uart.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "Beep.h"
#include "BreathLED.h"
#include "Key.h"
#include "Servo.h"
#include "Oled.h"
#include "mpu6050.h"
#include "Radar.h"
#include "RadarDisplay.h"
#include "Uart.h"
#include "Motion.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "vl53l0x_api.h"
#include "VL53L0X.h"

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

/* USER CODE BEGIN PV */

char display_buffer[20];

uint32_t now;
uint32_t last_key_scan = 0;
uint32_t radar_display_tick = 0;

VL53L0X_Error vl53_error = VL53L0X_ERROR_NONE;

// 报警距离三档：10cm / 20cm / 30cm
uint16_t dis_mode[3] = {100, 200, 300};
uint8_t dis_index = 0;

// USART 串口数据
char uart_command[64];
char uart_response[80];
char uart_screen[80];
uint32_t uart_display_tick = 0;
uint8_t uart_display_hold = 0;

uint32_t motion_update_tick = 0;
uint32_t motion_display_tick = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_I2C1_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
	
  OLED_Init();
	Beep_Init();
  BreathLED_Init();
  Servo_Init();
  Key_Init();
  Radar_Init();
  RadarDisplay_Init();
  Motion_Init();

  Uart_Init();

  MPU6050_CalibrateGyro();
  MPU6050_CalibrateAccel();

  BreathLED_Breath(3);

  OLED_Clear();

  OLED_ShowString(28, 0, "OpticRadar");
  OLED_ShowString(16, 2, "Laser Ranging");
  OLED_ShowString(22, 4, "Initializing");

  OLED_Refresh();

  HAL_Delay(1000);

  OLED_Clear();
	
  Radar_SetAlarmDistance(dis_mode[dis_index]);

  if (MPU6050_Init() != HAL_OK) {
    OLED_ShowString(0, 0, "MPU6050 Preparing...");
  }

  vl53_error = VL53L0X_Init();
  if (vl53_error == VL53L0X_ERROR_NONE) {
    OLED_ShowString(0, 2, "VL53 READY");
  }
  else {
    sprintf(display_buffer, "VL53 ERR:%d S%d", (int)vl53_error, (int)VL53L0X_GetInitStatus());
    OLED_ShowString(0, 2, display_buffer);
  }

  OLED_Refresh();
	

  // 静止校准
  MPU6050_CalibrateGyro();

  char uart_test[] = "Radar System Ready!\r\n";

  HAL_UART_Transmit(&huart1, (uint8_t *)uart_test, strlen(uart_test), 1000);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  
  while (1)
  {
    // 串口数据收发
    if (Uart_GetCommand(uart_command, sizeof(uart_command))) {
      // 串口数据传输
      sprintf(uart_response, "%s is ok", uart_command);

      Uart_SendString(uart_response);
      Uart_SendString("\r\n");

      // OLED 显示
      sprintf(uart_screen, "%s is ok!", uart_command);

      OLED_Clear();
      OLED_ShowString(0, 0, uart_screen);
      OLED_Refresh();

      uart_display_hold = 1;
      uart_display_tick = HAL_GetTick();
    }

    // 串口显示保持时间
    if (uart_display_hold && HAL_GetTick() - uart_display_tick >= 1000) {
      uart_display_hold = 0;
    }


    // SCAN / TRACK 模式
    if (Radar_GetMode() != RADAR_MODE_MOTION) {
      Radar_UpdateScanAngle();
      Radar_UpdateTrack();

      if (Radar_IsCurrentDistanceValid() && Radar_GetCurrentDistance() <= Radar_GetAlarmDistance()) {
        Beep_On();
      }
      else {
        Beep_Off();
      }

      if (!uart_display_hold && HAL_GetTick() - radar_display_tick >= 100) {
        radar_display_tick = HAL_GetTick();
        RadarDisplay_Draw();
      }
    }

    // MOTION 模式
    else {
      Beep_Off();

      // 每20ms更新运动数据
      if (HAL_GetTick() - motion_update_tick >= 20) {
        motion_update_tick = HAL_GetTick();

        Motion_Update();

        motion_update_tick = HAL_GetTick();
        Motion_Update();
        
      }

      // 每100ms刷新轨迹界面
      if (!uart_display_hold && HAL_GetTick() - motion_display_tick >= 100) {
        motion_display_tick = HAL_GetTick();
        Motion_Display();
      }
    }

    // 按键扫描
    now = HAL_GetTick();

    if (now - last_key_scan >= 10) {
      last_key_scan = now;

      Key_Scan();

      Key_Event_t key_event = Key_GetEvent(KEY_MODE);

      // 短按
      if (key_event == KEY_EVENT_PRESS) {
        if (Radar_GetMode() == RADAR_MODE_MOTION) {
          Radar_SetMode(RADAR_MODE_SCAN);
        }
        else if (Radar_GetMode() == RADAR_MODE_SCAN) {
          Radar_SetMode(RADAR_MODE_TRACK);
        }
        else {
          Radar_SetMode(RADAR_MODE_SCAN);
          }
      }

      // 长按1秒
      else if (key_event == KEY_EVENT_LONG_PRESS) {
        if (Radar_GetMode() != RADAR_MODE_MOTION) {
          Motion_Clear();
          Radar_SetMode(RADAR_MODE_MOTION);

          Beep_Off();
          motion_update_tick = HAL_GetTick();
          motion_display_tick = HAL_GetTick();
        }
      }

      // 报警距离切换键 PB14：短按循环 10cm -> 20cm -> 30cm
      if (Key_GetEvent(KEY_DIST) == KEY_EVENT_PRESS) {
        dis_index++;

        if (dis_index >= 3) {
          dis_index = 0;
        }

        Radar_SetAlarmDistance(dis_mode[dis_index]);
      }
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* USER CODE END 3 */
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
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
  /* USER CODE END 6 */
}
#endif 

/* USE_FULL_ASSERT */
