
#include <stdlib.h>
#include <stdio.h>

#include "cmsis_os.h"
#include "FreeRTOS.h"	  // ARM.FreeRTOS::RTOS:Core
#include "task.h"		  // ARM.FreeRTOS::RTOS:Core
#include "event_groups.h" // ARM.FreeRTOS::RTOS:Event Groups
#include "semphr.h"		  // ARM.FreeRTOS::RTOS:Core

#include "draw.h"
#include "resources.h"

#include "driver_lcd.h"
#include "driver_ir_receiver.h"
#include "driver_rotary_encoder.h"
#include "driver_mpu6050.h"

#define CAR_COUNT 3
#define CAR_WIDTH 12
#define CAR_LENGTH 15
#define ROAD_SPEED 6

#define NOINVERT false
#define INVERT true

static SemaphoreHandle_t g_xSemTicks;
static EventGroupHandle_t g_xEventCar; // 事件组
static TaskHandle_t g_TaskHandleCar2;
static TaskHandle_t g_TaskHandleCar3;

static uint32_t g_xres, g_yres, g_bpp;
static uint8_t *g_framebuffer;

struct car
{
	int x;
	int y;
	int control_key;
};

struct car g_cars[3] = {
	{0, 0, IR_KEY_1},
	{0, 17, IR_KEY_2},
	{0, 34, IR_KEY_3},
};

static const byte carImg[] = {
	0x40,
	0xF8,
	0xEC,
	0x2C,
	0x2C,
	0x38,
	0xF0,
	0x10,
	0xD0,
	0x30,
	0xE8,
	0x4C,
	0x4C,
	0x9C,
	0xF0,
	0x02,
	0x1F,
	0x37,
	0x34,
	0x34,
	0x1C,
	0x0F,
	0x08,
	0x0B,
	0x0C,
	0x17,
	0x32,
	0x32,
	0x39,
	0x0F,
};

static const byte roadMarking[] = {
	0x01,
	0x01,
	0x01,
	0x01,
	0x01,
	0x01,
	0x01,
	0x01,
};

static const byte clearImg[30] = {0};

static void ShowCar(struct car *pcar)
{
	draw_bitmap(pcar->x, pcar->y, carImg, CAR_WIDTH, CAR_LENGTH, NOINVERT, 0);
	draw_flushArea(pcar->x, pcar->y, CAR_WIDTH, CAR_LENGTH);
}

static void HideCar(struct car *pcar)
{
	draw_bitmap(pcar->x, pcar->y, clearImg, CAR_WIDTH, CAR_LENGTH, NOINVERT, 0);
	draw_flushArea(pcar->x, pcar->y, CAR_WIDTH, CAR_LENGTH);
}

#if 0
void car_test(void)
{
	/*初始化*/
	g_framebuffer = LCD_GetFrameBuffer(&g_xres, &g_yres, &g_bpp);
	draw_init();
	draw_end();

	draw_bitmap(0, 0, carImg, 15, 16, NOINVERT, 0);
	draw_flushArea(0, 0, 15, 16);

	draw_bitmap(0, 16, roadMarking, 8, 1, NOINVERT, 0);
	draw_flushArea(0, 16, 8, 1);

	/*循环*/
	while (1)
		;
}
#endif

static void Car1Task(void *params)
{
	struct ir_data idata;
	struct car *pcar = (struct car *)params; // 获取任务参数
	/* 创建自己的队列 */
	QueueHandle_t xQueueIR = xQueueCreate(10, sizeof(struct ir_data));

	/* 注册队列*/
	RegistQueueHandle(xQueueIR);
	/* 显示汽车*/
	ShowCar(pcar);
	/*获得信号量*/
	// xSemaphoreTake(g_xSemTicks, portMAX_DELAY);
	while (1)
	{
		/* 读取按键值: 读队列*/
		// xQueueReceive(xQueueIR, &idata, portMAX_DELAY);

		/* 控制汽车往右移动*/
		// if (idata.value == pcar->control_key)
		// {
		if (pcar->x < g_xres - CAR_WIDTH)
		{
			/* 隐藏汽车*/
			HideCar(pcar);
			/* 调整位置*/
			pcar->x += 1;
			if (pcar->x > g_xres - CAR_WIDTH)
				pcar->x = g_xres - CAR_LENGTH;
			/* 显示汽车*/
			ShowCar(pcar);

			vTaskDelay(50);

			if (pcar->x == g_xres - CAR_WIDTH)
			{
				/*释放信号量*/
				// xSemaphoreGive(g_xSemTicks);
				/* 设置事件组:bit0*/
				// xEventGroupSetBits(g_xEventCar, (1 << 0)); // 设置第0位

				/* 发出任务通知给car2 car3*/
				xTaskNotifyGive(g_TaskHandleCar2);

				xTaskNotify(g_TaskHandleCar3, 100, eSetValueWithOverwrite); // 通知car3任务

				vTaskDelete(NULL); // 删除任务
			}
		}
		// }
	}
}

static void Car2Task(void *params)
{
	struct ir_data idata;
	struct car *pcar = (struct car *)params; // 获取任务参数

	/* 创建自己的队列 */
	QueueHandle_t xQueueIR = xQueueCreate(10, sizeof(struct ir_data));

	/* 注册队列*/
	RegistQueueHandle(xQueueIR);
	/* 显示汽车*/
	ShowCar(pcar);
	/*获得信号量*/
	// xSemaphoreTake(g_xSemTicks, portMAX_DELAY);
	/* 等待事件：bit0*/
	// xEventGroupWaitBits(g_xEventCar, (1 << 0), pdTRUE, pdFALSE, portMAX_DELAY);
	/* 等待任务通知*/
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	while (1)
	{
		/* 读取按键值: 读队列*/
		// xQueueReceive(xQueueIR, &idata, portMAX_DELAY);

		/* 控制汽车往右移动*/
		// if (idata.value == pcar->control_key)
		// {
		if (pcar->x < g_xres - CAR_WIDTH)
		{
			/* 隐藏汽车*/
			HideCar(pcar);
			/* 调整位置*/
			pcar->x += 1;
			if (pcar->x > g_xres - CAR_WIDTH)
				pcar->x = g_xres - CAR_LENGTH;
			/* 显示汽车*/
			ShowCar(pcar);

			vTaskDelay(20);
			// mdelay(50);

			if (pcar->x == g_xres - CAR_WIDTH)
			{
				/*释放信号量*/
				// xSemaphoreGive(g_xSemTicks);
				/* 设置事件组:bit1*/
				// xEventGroupSetBits(g_xEventCar, (1 << 1)); // 设置第1位
				vTaskDelete(NULL); // 删除任务
			}
		}
		// }
	}
}

static void Car3Task(void *params)
{
	struct ir_data idata;
	struct car *pcar = (struct car *)params; // 获取任务参数
	uint32_t ulNotificationValue;			 // 通知值

	/* 创建自己的队列 */
	QueueHandle_t xQueueIR = xQueueCreate(10, sizeof(struct ir_data));

	/* 注册队列*/
	RegistQueueHandle(xQueueIR);
	/* 显示汽车*/
	ShowCar(pcar);

	/*获得信号量*/
	// xSemaphoreTake(g_xSemTicks, portMAX_DELAY);
	/* 等待事件：bit0 and bit1*/
	// xEventGroupWaitBits(g_xEventCar, (1 << 0) | (1 << 1), pdTRUE, pdTRUE, portMAX_DELAY);
	/* 等待任务通知*/
	do
	{
		xTaskNotifyWait(~0, ~0, &ulNotificationValue, portMAX_DELAY);
	} while (ulNotificationValue != 100);

	while (1)
	{
		/* 读取按键值: 读队列*/
		// xQueueReceive(xQueueIR, &idata, portMAX_DELAY);

		/* 控制汽车往右移动*/
		// if (idata.value == pcar->control_key)
		// {
		if (pcar->x < g_xres - CAR_WIDTH)
		{
			/* 隐藏汽车*/
			HideCar(pcar);
			/* 调整位置*/
			pcar->x += 1;
			if (pcar->x > g_xres - CAR_WIDTH)
				pcar->x = g_xres - CAR_LENGTH;
			/* 显示汽车*/
			ShowCar(pcar);

			vTaskDelay(50);
			// mdelay(50);

			if (pcar->x == g_xres - CAR_WIDTH)
			{
				/*释放信号量*/
				// xSemaphoreGive(g_xSemTicks);
				vTaskDelete(NULL); // 删除任务
			}
		}
		// }
	}
}

void car_game(void)
{
	int x, i, j;
	/*初始化*/
	g_framebuffer = LCD_GetFrameBuffer(&g_xres, &g_yres, &g_bpp);
	draw_init();
	draw_end();

	// g_xSemTicks = xSemaphoreCreateCounting(3, 1);
	// g_xSemTicks = xSemaphoreCreateBinary();
	// xSemaphoreGive(g_xSemTicks);
	// g_xSemTicks = xSemaphoreCreateMutex(); // 创建互斥信号量
	g_xEventCar = xEventGroupCreate();

	/* 话出路标*/
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 8; j++)
		{
			draw_bitmap(16 * j, 16 + 17 * i, roadMarking, 8, 1, NOINVERT, 0);
			draw_flushArea(16 * j, 16 + 17 * i, 8, 1);
		}
	}

/* 创建三个汽车任务*/
#if 0
	for (i = 0; i < 3; i++)
	{
		draw_bitmap(g_cars[i].x, g_cars[i].y, carImg, 15, 16, NOINVERT, 0);
		draw_flushArea(g_cars[i].x, g_cars[i].y, 15, 16);
	}
#endif
	xTaskCreate(Car1Task, "Car1", 128, &g_cars[0], osPriorityNormal, NULL);
	xTaskCreate(Car2Task, "Car2", 128, &g_cars[1], osPriorityNormal + 1, &g_TaskHandleCar2);
	xTaskCreate(Car3Task, "Car3", 128, &g_cars[2], osPriorityNormal + 1, &g_TaskHandleCar3);
}
