#include "stdio.h"	
#include "sys.h"
#include "USART3.h"
/*******************************************************************
********************************************************************
* 名称：void uart3_init(u32 bound)
* 功能：将UART3，使用PB10,PB11，复用为串口，115200 8N1 HardwareFlowControl_None
* 参数：u32 bound  波特率
* 返回值：
* 版本：v1
* 作者：leo
* 日期：2023-8-25
* 备注：
* 
* 
*********************************************************************
*********************************************************************/

#if SYSTEM_SUPPORT_OS
//#include "includes.h"					//ucos 使用
#include "FreeRTOS.h"
#endif

//#if 1
//#pragma import(__use_no_semihosting)             
////标准库需要的支持函数                 
//struct __FILE 
//{ 
//	int handle; 

//}; 

//FILE __stdout;       
////定义_sys_exit()以避免使用半主机模式    
//void _sys_exit(int x) 
//{ 
//	x = x; 
//} 
////重定义fputc函数 
//int fputc(int ch, FILE *f)
//{      
//	while((USART3->SR&0X40)==0);//循环发送,直到发送完毕   
//    USART3->DR = (u8) ch;      
//	return ch;
//}
//#endif 


u8 USART3_RX_BUF[USART3_REC_LEN];     //接收缓冲,最大USART_REC_LEN个字节.
//接收状态
//bit15，	接收完成标志
//bit14，	接收到0x0d
//bit13~0，	接收到的有效字节数目
u16 USART3_RX_STA=0;       //接收状态标记	  

void uart3_init(u32 bound)
{

//初始化io管脚类型的结构体变量
GPIO_InitTypeDef  gpio_init_type_struct;

//初始化串口的结构体变量（波特率，校验位，停止位，传输字长）
USART_InitTypeDef  usart_init_type_strcut;

//初始化中断优先级的结构体变量（抢占优先级，响应优先级）
NVIC_InitTypeDef  nvic_init_type_strcut;


//使能时钟 GPIOB,因为UART3 ,用到PB10  PB11 两个管脚
RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB ,ENABLE);
//使能复用功能时钟
// RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO ,ENABLE);
//使能uart3时钟
RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3 , ENABLE);
//复位串口1
//USART_DeInit(USART3);


//初始化io口，使其成为TX
// PB10 = TX   
gpio_init_type_struct.GPIO_Pin = GPIO_Pin_10 ;         //那个管脚
gpio_init_type_struct.GPIO_Speed = GPIO_Speed_50MHz;  //管脚的速率
gpio_init_type_struct.GPIO_Mode = GPIO_Mode_AF_PP ;   //复用推挽输出
GPIO_Init(GPIOB,&gpio_init_type_struct);

//初始化io口，使其成为RX
// PB11 = RX
gpio_init_type_struct.GPIO_Pin = GPIO_Pin_11 ;          //那个管脚
gpio_init_type_struct.GPIO_Speed = GPIO_Speed_50MHz;    //管脚的速率
gpio_init_type_struct.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
GPIO_Init(GPIOB,&gpio_init_type_struct);

//串口参数初始化 115200 8N1  TX/RX  NC
usart_init_type_strcut.USART_BaudRate = bound; //波特率
usart_init_type_strcut.USART_HardwareFlowControl = USART_HardwareFlowControl_None; //无硬件流控
usart_init_type_strcut.USART_Mode = USART_Mode_Rx | USART_Mode_Tx ;                //串口收，发模式
usart_init_type_strcut.USART_Parity = USART_Parity_No;                             //无校验
usart_init_type_strcut.USART_StopBits = USART_StopBits_1;                          //停止位1bit
usart_init_type_strcut.USART_WordLength = USART_WordLength_8b;                     //数据位8bit
USART_Init(USART3,&usart_init_type_strcut);



//设置中断优先级
//nvic_init_type_strcut.NVIC_IRQChannel = USART3_IRQn ;       //中断通道，具体是哪个外设产生的中断
//nvic_init_type_strcut.NVIC_IRQChannelCmd = ENABLE;          //使能通道
//nvic_init_type_strcut.NVIC_IRQChannelPreemptionPriority =1; //抢占优先级
//nvic_init_type_strcut.NVIC_IRQChannelSubPriority = 1;       //响应优先级
//NVIC_Init(&nvic_init_type_strcut);

//串口接收非空中断使能开启
//USART_ITConfig(USART3,  USART_IT_RXNE,ENABLE);

//使能uart1（在所有都初始化ok以后，最后使能串口）
USART_Cmd(USART3,ENABLE);
}

/*******************************************************************
********************************************************************
* 名称：USART3_IRQHandler(void) 
* 功能：串口uart3 接收到内容时，响应的中断服务程序
* 参数：
* 返回值：
* 版本：v1
* 作者：matt
* 日期：2021-11-02
* 备注：
* 
* 
*********************************************************************
***********
加载更多*/
void USART3_IRQHandler(void)                 //串口3中断服务程序
{
u8 Res;
// uart_flag = 3;//  串口选择标志位
if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)   //接收中断(接收到的数据必须是0x0d 0x0a结尾)
{
USART_ClearITPendingBit(USART3,USART_IT_RXNE);      // 清除接收中断标志位
if(USART_GetFlagStatus(USART3,USART_FLAG_ORE)== SET)  // 检查串口溢出ORE标志是否产生
{
USART_ClearFlag(USART3,USART_FLAG_ORE);         // 清除串口溢出
USART_ReceiveData(USART3);                      // 读一个字节 数据，让usart恢复正常
}

Res = USART_ReceiveData(USART3);                    //(USART1->DR); //读取接收到的数据
if((USART3_RX_STA&0x8000)==0)                       //接收未完成
{
if(USART3_RX_STA&0x4000)                        //接收到了0x0d
{
if(Res!=0x0a)
{
USART3_RX_STA=0;//接收错误,重新开始
}
else
{
USART3_RX_STA|=0x8000; //接收完成了 
}
}
else //还没收到0X0D
{
if(Res==0x0d)
{
USART3_RX_STA|=0x4000;
}
else
{
USART3_RX_BUF[USART3_RX_STA&0X3FFF]=Res ;
USART3_RX_STA++;
if(USART3_RX_STA>(USART3_REC_LEN-1))
{
USART3_RX_STA=0;//接收数据错误,重新开始接收  
} 
}  
}
}     
  } 

}