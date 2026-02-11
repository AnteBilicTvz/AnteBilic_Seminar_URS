/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  * opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "iwdg.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32f4xx_it.h"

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
int8_t step = 1 ; //step varijabla sluzi za velicinu koraka serva, u stupnjevima
volatile uint8_t servo_angle_x = 90; // postavlja servo x u 90 stupnjeva
volatile uint8_t servo_angle_y = 90; // postavlja servo y u 90 stupnjeva
volatile int16_t rawVal_x = 0; // adc vrijednost za x os
volatile int16_t rawVal_y = 0; // adc vrijednost za y os
volatile uint16_t LED_arr[4] = {GPIO_PIN_6, GPIO_PIN_7, GPIO_PIN_8, GPIO_PIN_9 }; // niz napravljen za kontrolu ledica pomoću g_list_btn varijable
volatile uint16_t SERVO_MIN = 500; // minimalna moguća vrijednost za servo, 0 stupnjeva
volatile uint16_t SERVO_MAX = 2500; // maksimalna moguća vrijednost, 180 stupnjeva
volatile uint16_t JOY_CENTER = 2048; // sredina gljivice, vrijednost koju čita adc kada joystick stoji mirno
volatile uint16_t IDLE_JOY_ZONE = 200; // dead zone od 200 oko JOY_CENTAR kako nebi bilo krivih očitavanja dok je joystick miran jer vrijednost "šeta"
static uint16_t pulse_x ; // varijabla za puls PWM-a
static uint16_t pulse_y ; // varijabla za puls PWM-a
volatile uint8_t g_list_btn = 0; // varijabla za brojač koji se koristi za registar
volatile uint8_t pos_x[4] = {255,255,255,255}; // niz u koji se spremaju vrijednosti "servo_angle_x", to je registar X
volatile uint8_t pos_y[4] = {255,255,255,255};// niz u koji se spremaju vrijednosti "servo_angle_y", to je registar y
volatile uint8_t update_servo_flag = 0; // zastavica koja služi za ažuriranje pozicije preko registra
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void set_servo_x(uint8_t angle_x) // funkcija koja služi za postavljanje  X serva na željeni kut
{
	if (angle_x > 180){angle_x = 180 ; } // zastita od prevelike sirine signala

	 pulse_x = SERVO_MIN + ((uint32_t)angle_x *(SERVO_MAX - SERVO_MIN))/180 ; // jednadzba koja pretvara kut u puls za PWM

	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse_x); // predavanje vrijednosti pwmu
}
void set_servo_y( uint8_t angle_y)// funkcija koja služi za postavljanje  Y serva na željeni kut
{
	if (angle_y > 180){angle_y = 180 ; } // zastita od prevelike sirine signala

	pulse_y = SERVO_MIN + ((uint32_t)angle_y *(SERVO_MAX - SERVO_MIN))/180 ;//jednadzba koja pretvara kut u puls za PWM

	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, pulse_y); //predavanje vrijednosti pwmu


}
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
  MX_GPIO_Init(); // inicijalizacija GPIO pinova
  MX_ADC1_Init(); // inicijalizacija X ADC konvertera
  MX_ADC2_Init(); // inicijalizacija Y ADC konvertera
  MX_IWDG_Init(); // inicijalizacija Watchdog-a
  MX_TIM3_Init(); // inicijalizacija timera za PWM
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1); // paljenje pwm-a za servo X osi - PA6
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2); // paljenje pwm-a za servo Y osi - PA7
  set_servo_x(servo_angle_x);
  set_servo_y(servo_angle_y);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
 HAL_ADC_Start(&hadc1); // paljenje ADC konvertera PA0-x os
 HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY); // pali prvi adc
 rawVal_x = HAL_ADC_GetValue(&hadc1); // citanje ad
HAL_Delay(10);
 HAL_ADC_Start(&hadc2);
 HAL_ADC_PollForConversion(&hadc2, HAL_MAX_DELAY); // pali drugi adc
 rawVal_y = HAL_ADC_GetValue(&hadc2);
 HAL_Delay(10);// cita drugi adc
//-----------------------PWM GENERATION---------------------------------------
	if ( update_servo_flag == 1) // uvjet koji se ispunjava jedino ako se koristi tipkalo za GO-TO-POSITION
	{
    	set_servo_x(servo_angle_x); //poziva funkciju za postavljanje serva na poziciju iz registra
    	set_servo_y(servo_angle_y);//poziva funkciju za postavljanje serva na poziciju iz registra
    	update_servo_flag = 0;//spusta zastavicu da ju iduci put mozemo podici
	}

 int16_t direction_x = rawVal_x - JOY_CENTER; //uzima vrijednost koju ADC cita i oduzima centralnu vrijedntost raspona
 int16_t direction_y = rawVal_y - JOY_CENTER;//uzima vrijednost koju ADC cita i oduzima centralnu vrijedntost raspona
                                            //ako je joystick na sredini i miran vrijednost ce se vrtiti oko nule


//direction_x > IDLE_JOY_ZONE && servo_angle_x < 180
	if(direction_x > IDLE_JOY_ZONE && servo_angle_x < 180 )//uvjet ce se ispuniti ako je "direction_x" veci od 200 sto nam je potvrda da se gljivica pomaknla
	{
		servo_angle_x = servo_angle_x + step ; // povećava kut za odredjeni korak
		set_servo_x(servo_angle_x); // predaje povecani kut funkciji
	}
	if(direction_x < -IDLE_JOY_ZONE && servo_angle_x > 0)
	{
		servo_angle_x = servo_angle_x - step ;
		set_servo_x(servo_angle_x);
		//HAL_Delay(15);
	}
	if(direction_y > IDLE_JOY_ZONE && servo_angle_y < 180)
	{
		servo_angle_y = servo_angle_y + step ;
		set_servo_y(servo_angle_y);
		//HAL_Delay(15);
	}
	if(direction_y < -IDLE_JOY_ZONE && servo_angle_y > 0)
	{
		servo_angle_y = servo_angle_y - step ;
		set_servo_y(servo_angle_y);
		//HAL_Delay(15);
	}
//__disable_irq();
	static uint8_t last_pos = 0; //varijabla koja pamti poziciju registru koja je bila prije trenutne
	static uint32_t LastBlink = 0 ; //pamti zadnje vrijeme promjene stanja ledice
	static uint8_t blink_state = 0; // stanje ledice, 1 ili 0

	if(last_pos != g_list_btn){ //uvjet koji osigurava da se pozicija promjenila
		HAL_GPIO_WritePin(GPIOC, LED_arr[last_pos], RESET ); // osigurava da se ledica prethodne pozicije ugasila
		last_pos = g_list_btn; //trenutna vrijednost postaje prethodna za iducu promjenu
	}

	if( pos_x[g_list_btn] ==  255 && pos_y[g_list_btn] ==  255) //provjerava ako je pozicija prazna
	{

	uint32_t now = HAL_GetTick(); //varijabla now sprema 32bitnu vrijednost GetTick-a
	if ((now -  LastBlink) >= 500 ){//uvjet se ispunjava samo ako su sadašnje i prošlo vrijeme manje od 500ms
			LastBlink = now ; //sadasnje vrijeme postaje proslo vrijeme
			blink_state ^= 1; // blinkstate radi na XOR logici
			HAL_GPIO_WritePin(GPIOC , LED_arr[g_list_btn], blink_state); }//mijenja stanje ledice
	}


	else if(pos_x[g_list_btn] != 255 || pos_y[g_list_btn] != 255) // ako je vrijednost upisana ledica svjetli
	{
		HAL_GPIO_WritePin(GPIOC, LED_arr[g_list_btn], SET );
		blink_state = 0; //vraca blinkstate na 0 kako bi xor radio iduci put
	}
//__enable_irq();


HAL_IWDG_Refresh(&hiwdg); //reset watchdoga
  }

  /* USER CODE END 3 */
}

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_LSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  * where the assert_param error has occurred.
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
