
/********************************** (C) COPYRIGHT *******************************
* File Name          : SPI.C
* Author             : WCH
* Version            : V1.0
* Date               : 2017/01/20
* Description        : CH554 SPI������ģʽ�ӿں���
ע��Ƭѡ��Чʱ���ӻ����Զ�����SPI0_S_PRE��Ԥ��ֵ��������λ��������������ÿ�����Ƭѡ
��Чǰ��SPI0_S_PRE�Ĵ���д��Ԥ��ֵ�������������˶����׸������ֽڣ�����ʱע���������� 
ȡ��SPI0_S_PRE�����ֵ����һ��S0_IF_BYTE�жϡ�
���Ƭѡ����Ч����Ч���ӻ����Ƚ��з��͵Ļ�����ð���������ֽڷŵ�SPI0_S_PRE�Ĵ����У�
����Ѿ�����Ƭѡ��Ч�Ļ�����������ʹ��SPI0_DATA�Ϳ���
*******************************************************************************/

//#include "..\Public\CH554.H"                                                          //������Ϣ��ӡ
//#include "..\Public\Debug.H"
#include "spi.h"

#pragma  NOAREGS

/*******************************************************************************
* Function Name  : SPIMasterModeSet( UINT8 mode ) 
* Description    : SPI����ģʽ��ʼ��
* Input          : UINT8 mode						 
* Output         : None
* Return         : None
*******************************************************************************/
void SPIMasterModeSet(UINT8 mode)
{
    SPI0_SETUP &= ~bS0_MODE_SLV;                                              //Masterģʽ
    if(mode == 0){
      SPI0_CTRL = SPI0_CTRL & ~(bS0_MST_CLK | bS0_CLR_ALL) | bS0_MOSI_OE | bS0_SCK_OE;//ģʽ0			
    }			
    else if(mode == 3){
      SPI0_CTRL = SPI0_CTRL & ~bS0_CLR_ALL | bS0_MST_CLK | bS0_MOSI_OE | bS0_SCK_OE;//ģʽ3
    }			
    SPI0_CTRL &= ~bS0_MISO_OE;
    P1_MOD_OC &= 0x0F;
    P1_DIR_PU |= 0xB0;                                                        //SCS,MOSI,SCK���������
    P1_DIR_PU &= 0xBF;                                                        //MISO�踡������
}

/*******************************************************************************
* Function Name  : CH554SPIInterruptInit()
* Description    : CH554SPI�жϳ�ʼ��
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void CH554SPIInterruptInit()
{
    //IP_EX |= bIP_SPI0;                                                       //SPI0�ж����ȼ�����
    SPI0_SETUP |= bS0_IE_FIFO_OV | bS0_IE_BYTE;                                //ʹ�ܽ���1�ֽ��жϣ�ʹ��FIFO����ж�
    SPI0_CTRL |= bS0_AUTO_IF;                                                  //�Զ���S0_IF_BYTE�жϱ�־
    SPI0_STAT |= 0xff;                                                         //���SPI0�жϱ�־
#ifdef SPI_Interrupt
    IE_SPI0 = 1;                                                               //ʹ��SPI0�ж�
#endif
}

/*******************************************************************************
* Function Name  : CH554SPIMasterWrite(UINT8 dat)
* Description    : CH554Ӳ��SPIд����,����ģʽ
* Input          : UINT8 dat   ����
* Output         : None
* Return         : None
*******************************************************************************/
void CH554SPIMasterWrite(UINT8 dat)
{
    SPI0_DATA = dat;                                                           
    while(S0_FREE == 0);													   //�ȴ��������		
//���bS0_DATA_DIRΪ1���˴�����ֱ�Ӷ�ȡһ���ֽڵ��������ڿ��ٶ�д	
}

/*******************************************************************************
* Function Name  : CH554SPIMasterRead( )
* Description    : CH554Ӳ��SPI0�����ݣ�����ģʽ
* Input          : None
* Output         : None
* Return         : UINT8 ret   
*******************************************************************************/
UINT8 CH554SPIMasterRead()
{
    SPI0_DATA = 0xff;
    while(S0_FREE == 0);
    return SPI0_DATA;
}

/*******************************************************************************
* Function Name  : SPISlvModeSet( ) 
* Description    : SPI�ӻ�ģʽ��ʼ��
* Input          : None						 
* Output         : None
* Return         : None
*******************************************************************************/
void SPISlvModeSet( )
{
    SPI0_SETUP |= bS0_MODE_SLV;                                               //Slvģʽ
    SPI0_CTRL = SPI0_CTRL & ~( bS0_CLR_ALL | bS0_MOSI_OE | bS0_MISO_OE | bS0_SCK_OE) | bS0_AUTO_IF;//��дFIFO,�Զ���S0_IF_BYTE��־
    P1_MOD_OC &= 0x0F;
    P1_DIR_PU &= 0x0F;                                                        //SCS,MOSI,SCK,MISOȫ���ø�������
}

/*******************************************************************************
* Function Name  : CH554SPISlvWrite(UINT8 dat)
* Description    : CH554Ӳ��SPIд���ݣ��ӻ�ģʽ
* Input          : UINT8 dat   ����
* Output         : None
* Return         : None
*******************************************************************************/
void CH554SPISlvWrite(UINT8 dat)
{
    while(S0_IF_BYTE);
    S0_IF_BYTE = 0;
    SPI0_DATA = dat;                                                           
}

/*******************************************************************************
* Function Name  : CH554SPISlvRead( )
* Description    : CH554Ӳ��SPI0�����ݣ��ӻ�ģʽ
* Input          : None
* Output         : None
* Return         : UINT8 ret   
*******************************************************************************/
UINT8 CH554SPISlvRead()
{
    while(S0_IF_BYTE);
    S0_IF_BYTE = 0;	
    return SPI0_DATA;
}

#if SPI_Interrupt
/*******************************************************************************
* Function Name  : ADCInterrupt(void)
* Description    : ADC �жϷ������
*******************************************************************************/
void	SPIInterrupt( void ) interrupt INT_NO_SPI0 using 1                       //SPI�жϷ������,ʹ�üĴ�����1
{ 
}
#endif

