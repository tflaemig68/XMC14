/***************************************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, QD electronic SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
****************************************************************************************************/
#include <oledfont.h>
#include "oled.h"
#include "string.h"
#include "gui.h"

/*******************************************************************
 * @name       :void GUI_Fill(u8 sx,u8 sy,u8 ex,u8 ey,u8 color)
 * @date       :2018-08-27 
 * @function   :fill the specified area
 * @parameters :sx:the beginning x coordinate of the specified area
                sy:the beginning y coordinate of the specified area��
								   it must be set 0~3
								ex:the ending x coordinate of the specified area
								ey:the ending y coordinate of the specified area,
								   it must be set 0~3
								color:the color value of the the specified area
								      1-white
											0-black
 * @retvalue   :None
********************************************************************/
void GUI_Fill(u8 sx,u8 sy,u8 ex,u8 ey,u8 color)
{  	
	u8 i,j,dat;			
	u8 width=ex-sx+1; 		//�õ����Ŀ��
	u8 height=ey-sy+1;		//�߶�
	if(color)
	{
		dat = 0xff;
	}
	else
	{
		dat = 0;
	}
	for(i=0;i<height;i++)
	{
		OLED_Set_Pos(sx, sy+i); 
		for(j=0;j<width;j++)
		{
				//OLED_WR_Byte(dat,OLED_DATA);
				OLED_WriteData(dat);
		}		
	}
}

/*****************************************************************************
 * @name       :void GUI_ShowChar(u8 x,u8 y,u8 chr,u8 Char_Size,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display a single English character
 * @parameters :x:the bebinning x coordinate of the Character display position
                y:the bebinning y coordinate of the Character display position,
								  it must be set 0~3
								chr:the ascii code of display character(0~94)
								Char_Size:the size of display character(8,16)
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/ 
void GUI_ShowChar(u8 x,u8 y,u8 chr,u8 Char_Size,u8 mode)
{      	
	  unsigned char c=0,i=0,j=0;
	  u8 dat[8];
		c=chr-' ';//�õ�ƫ�ƺ��ֵ			
		if(x>OLED_WIDTH-1)
		{
			x=0;
			y=y+2;
		}
		if(Char_Size ==16)
		{
		  for(j=0;j<2;j++)
			{
				OLED_Set_Pos(x,y+j);
				for(i=0;i<8;i++)
				{
					if(mode)
					{
						//OLED_WR_Byte(F8X16[c*16+i+j*8],OLED_DATA);
						dat[i] = F8X16[c*16+i+j*8];
					}
					else
					{
						//OLED_WR_Byte(~(F8X16[c*16+i+j*8]),OLED_DATA);
						dat[i] = ~F8X16[c*16+i+j*8];
					}
				}
				OLED_WriteDataS(dat, 8);
			}
		 }
		 else 
		 {	
				OLED_Set_Pos(x,y);
				for(i=0;i<6;i++)
				{
				  if(mode)
					{
						//OLED_WR_Byte(F6x8[c][i],OLED_DATA);
						dat[i] = F6x8[c][i];
					}
					else
					{
						//OLED_WR_Byte(~(F6x8[c][i]),OLED_DATA);
						dat[i] = ~F6x8[c][i];
					}
				}
				OLED_WriteDataS(dat, 6);
		}
}

/*****************************************************************************
 * @name       :void GUI_ShowString(u8 x,u8 y,u8 *chr,u8 Char_Size,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display English string
 * @parameters :x:the bebinning x coordinate of the English string
                y:the bebinning y coordinate of the English string
								  it must be set 0~3
								chr:the start address of the English string
								Char_Size:the size of display character
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/   	  
void GUI_ShowString(u8 x,u8 y,char *chr,u8 Char_Size,u8 mode)
{
	unsigned char j=0,csize;
	if(Char_Size == 16)
  {
	  csize = Char_Size/2;
	}
  else if(Char_Size == 8)
  {
	  csize = Char_Size/2+2;
	}
	else
	{
		return;
	}
	while (chr[j]!='\0')
	{		
		GUI_ShowChar(x,y,chr[j],Char_Size,mode);
		x+=csize;
		if(x>120)
		{
			x=0;
			y+=Char_Size/8;
		}
		j++;
	}
}

/*****************************************************************************
 * @name       :u32 mypow(u8 m,u8 n)
 * @date       :2018-08-27 
 * @function   :get the nth power of m (internal call)
 * @parameters :m:the multiplier
                n:the power
 * @retvalue   :the nth power of m
******************************************************************************/ 
static u32 mypow(u8 m,u8 n)
{
	u32 result=1;	 
	while(n--)result*=m;    
	return result;
}

/*****************************************************************************
 * @name       :void GUI_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 Size,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display number
 * @parameters :x:the bebinning x coordinate of the number
                y:the bebinning y coordinate of the number
								  it must be set 0~3
								num:the number(0~4294967295)
								len:the length of the display number
								Size:the size of display number
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/  			 
void GUI_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 Size,u8 mode)
{         	
	u8 t,temp;
	u8 enshow=0,csize;
  if(Size == 16)
  {
	  csize = Size/2;
	}
  else if(Size == 8)
  {
	  csize = Size/2+2;
	} 	
	else
	{
		return;
	}
	for(t=0;t<len;t++)
	{
		temp=(num/mypow(10,len-t-1))%10;
		if(enshow==0&&t<(len-1))
		{
			if(temp==0)
			{
				GUI_ShowChar(x+csize*t,y,' ',Size,mode);
				continue;
			}
			else 
			{
				enshow=1; 
		 	}
		}
	 	GUI_ShowChar(x+csize*t,y,temp+'0',Size,mode); 
	}
}  

/*****************************************************************************
 * @name       :void GUI_ShowFont16(u8 x,u8 y,u8 *s,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display a single 16x16 Chinese character
 * @parameters :x:the bebinning x coordinate of the Chinese character
                y:the bebinning y coordinate of the Chinese character
								  it must be set 0~3
								s:the start address of the Chinese character
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/ 
void GUI_ShowFont16(u8 x,u8 y,char *s,u8 mode)
{
	u8 i,j,k;
	u16 num;
	u8 dat[16];
	num = sizeof(cfont16)/sizeof(typFNT_GB16);
  for(i=0;i<num;i++)
	{
		if((cfont16[i].Index[0]==*s)&&(cfont16[i].Index[1]==*(s+1)))
		{
			for(k=0;k<2;k++)
			{
			  OLED_Set_Pos(x,y+k);
				for(j=0;j<16;j++)
				{
					if(mode)
					{
						dat[j] = cfont16[i].Msk[j+k*16];
					}
					else
					{
						dat[j] = ~(cfont16[i].Msk[j+k*16]);
					}
					//OLED_WR_Byte(tmp,OLED_DATA);
				}
				OLED_WriteDataS(dat, 16);
			}	
			break;
		}	
	}
}

/*****************************************************************************
 * @name       :void GUI_ShowFont24(u8 x,u8 y,u8 *s,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display a single 24x24 Chinese character
 * @parameters :x:the bebinning x coordinate of the Chinese character
                y:the bebinning y coordinate of the Chinese character
								  it must be set 0~3
								s:the start address of the Chinese character
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/ 
void GUI_ShowFont24(u8 x,u8 y,char *s,u8 mode)
{
	u8 i,j,k;
	u8 dat[24];
	u16 num;
	num = sizeof(cfont24)/sizeof(typFNT_GB24);
  for(i=0;i<num;i++)
	{
		if((cfont24[i].Index[0]==*s)&&(cfont24[i].Index[1]==*(s+1)))
		{
			for(k=0;k<3;k++)
			{
			  OLED_Set_Pos(x,y+k);
				for(j=0;j<24;j++)
				{
					if(mode)
					{
						dat[j] = cfont24[i].Msk[j+k*24];
					}
					else
					{
						dat[j] = ~(cfont24[i].Msk[j+k*24]);
					}
					//OLED_WR_Byte(tmp,OLED_DATA);
				}
				OLED_WriteDataS(dat, 24);
			}	
			break;
		}	
	}
}

/*****************************************************************************
 * @name       :void GUI_ShowFont32(u8 x,u8 y,u8 *s,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display a single 32x32 Chinese character
 * @parameters :x:the bebinning x coordinate of the Chinese character
                y:the bebinning y coordinate of the Chinese character
								  it must be set 0~3
								s:the start address of the Chinese character
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/ 
void GUI_ShowFont32(u8 x,u8 y,char *s,u8 mode)
{
	u8 i,j,k;
	u16 num;
	u8 dat[32];
	num = sizeof(cfont32)/sizeof(typFNT_GB32);
  for(i=0;i<num;i++)
	{
		if((cfont32[i].Index[0]==*s)&&(cfont32[i].Index[1]==*(s+1)))
		{
			for(k=0;k<4;k++)
			{
			  OLED_Set_Pos(x,y+k);
				for(j=0;j<32;j++)
				{
					if(mode)
					{
						dat[j] = cfont32[i].Msk[j+k*32];
					}
					else
					{
						dat[j] = ~(cfont32[i].Msk[j+k*32]);
					}
					//OLED_WR_Byte(tmp,OLED_DATA);
				}
				OLED_WriteDataS(dat, 32);
			}	
			break;
		}	
	}
}

/*****************************************************************************
 * @name       :void GUI_ShowCHinese(u8 x,u8 y,u8 hsize,u8 *str,u8 mode)
 * @date       :2018-08-27 
 * @function   :Display Chinese strings
 * @parameters :x:the bebinning x coordinate of the Chinese strings
                y:the bebinning y coordinate of the Chinese strings
								  it must be set 0~3
								size:the size of Chinese strings
								str:the start address of the Chinese strings
								mode:0-white background and black character
								     1-black background and white character
 * @retvalue   :None
******************************************************************************/	   		   
void GUI_ShowCHinese(u8 x,u8 y,u8 hsize,char *str,u8 mode)
{ 
	while(*str!='\0')
	{
		if(hsize == 16)
		{
			GUI_ShowFont16(x,y,str,mode);
		}
		else if(hsize == 24)
		{
			GUI_ShowFont24(x,y,str,mode);
		}
		else if(hsize == 32)
		{
			GUI_ShowFont32(x,y,str,mode);
		}
		else
		{
			return;
		}
		x+=hsize;
		if(x>OLED_WIDTH-hsize)
		{
			x=0;
			y+=hsize/8;
		}
		str+=2;
	}			
}

/*****************************************************************************
 * @name       :void GUI_DrawBMP(u8 x,u8 y,u8 width, u8 height, u8 BMP[])
 * @date       :2018-08-27 
 * @function   :Display a BMP monochromatic picture
 * @parameters :x:the bebinning x coordinate of the BMP monochromatic picture
                y:the bebinning y coordinate of the BMP monochromatic picture
								  it must be set 0~3
								width:the width of BMP monochromatic picture
								height:the height of BMP monochromatic picture
								BMP:the start address of BMP monochromatic picture array

 * @retvalue   :None
******************************************************************************/ 
void GUI_DrawBMP(u8 x,u8 y,u8 width, u8 height, char* BMP)
{ 	
 u8 i,j;
 u8 dat[OLED_WIDTH];
 for(i=0;i<(height+7)/8;i++)
 {
		OLED_Set_Pos(x,y+i);
		for(j=0;j<width;j++)
		{
		   	dat[j] = BMP[i*width+j];
			//OLED_WR_Byte(tmp,OLED_DATA);
		}
		OLED_WriteDataS(dat, width);

 } 
}

/**
 * @brief Liefert eine Hintergrundspalte mit Y-Achse, Raster und ggf. Nulllinie.
 * @param[in] scope Plotgeometrie.
 * @param[in] column Relative X-Position.
 * @param[in] page Relative OLED-Seite.
 * @return Acht vertikale Pixel als ein Byte.
 */
static uint8_t GUI_ScopeBackground(const GUI_Scope_t *scope,
                                    uint8_t column, uint8_t page)
{
    uint8_t bits = 0U;
    uint8_t bottom = (uint8_t)(scope->pages * 8U - 1U);
    if (column == 0U) { return 0xFFU; } /* Linke Y-Achse. */
    if (page == scope->pages - 1U) { bits = 0x80U; } /* Zeitachse unten. */
    if ((column & 7U) == 0U) {
        if (page == 0U) { bits |= 1U; }
        if (!scope->signed_scale && page == (bottom / 2U) / 8U) {
            bits |= (uint8_t)(1U << ((bottom / 2U) % 8U));
        }
    }
    /* Bei bipolarer Skala ist 0 auf demselben Pixel wie der Plotwert 0.
     * Durchgehende Linie, auch wenn alte Messpunkte ueberschrieben werden. */
    if (scope->signed_scale) {
        uint8_t zero_y = (uint8_t)(bottom - bottom / 2U);
        if (page == zero_y / 8U) { bits |= (uint8_t)(1U << (zero_y % 8U)); }
    }
    return bits;
}

/** @brief Gemeinsame Bereichspruefung und Rasterinitialisierung.
 * @param[out] scope Zustandspuffer.
 * @param[in] x Linke Pixelspalte.
 * @param[in] first_page Erste OLED-Seite.
 * @param[in] width Breite in Pixeln.
 * @param[in] pages Hoehe in OLED-Seiten.
 * @param[in] maximum Interne positive Skalenbreite.
 * @param[in] signed_scale true fuer eine zusaetzliche Nulllinie.
 * @return true bei erfolgreicher Initialisierung.
 */
static bool GUI_ScopeInitCommon(GUI_Scope_t *scope, uint8_t x, uint8_t first_page,
                                uint8_t width, uint8_t pages, uint16_t maximum,
                                bool signed_scale)
{
    uint8_t row[OLED_WIDTH]; /* Nur beim Umschalten ein Seitenpuffer. */
    if (scope == NULL) { return false; }
    scope->ready = false;
    if (width < 2U || pages == 0U || maximum == 0U ||
        (uint16_t)x + width > OLED_WIDTH ||
        (uint16_t)first_page + pages > OLED_PAGES) {
        return false;
    }
    scope->x = x;
    scope->first_page = first_page;
    scope->width = width;
    scope->pages = pages;
    scope->maximum = maximum;
    scope->signed_scale = signed_scale;
    scope->next = 0U;
    for (uint8_t p = 0U; p < pages; ++p) {
        for (uint8_t col = 0U; col < width; ++col) {
            row[col] = GUI_ScopeBackground(scope, col, p);
        }
        OLED_Set_Pos(x, (uint8_t)(first_page + p));
        OLED_WriteDataS(row, width);
    }
    scope->ready = true;
    return true;
}


bool GUI_ScopeInit(GUI_Scope_t *scope, uint8_t x, uint8_t first_page,
                   uint8_t width, uint8_t pages, uint16_t maximum)
{
    return GUI_ScopeInitCommon(scope, x, first_page, width, pages, maximum, false);
}

bool GUI_ScopeInitSigned(GUI_Scope_t *scope, uint8_t x, uint8_t first_page,
                        uint8_t width, uint8_t pages, uint16_t amplitude)
{
    if (amplitude == 0U || amplitude > 32767U) {
        if (scope != NULL) { scope->ready = false; }
        return false;
    }
    return GUI_ScopeInitCommon(scope, x, first_page, width, pages,
                               (uint16_t)(2U * amplitude), true);
}

void GUI_ScopePlotSigned(GUI_Scope_t *scope, int32_t value)
{
    int32_t amplitude;
    if (scope == NULL || !scope->ready || !scope->signed_scale) { return; }
    amplitude = (int32_t)(scope->maximum / 2U);
    if (value < -amplitude) { value = -amplitude; }
    if (value > amplitude) { value = amplitude; }
    /* Den Bereich -20..+20 z.B. auf 0..40 verschieben. Erst begrenzen,
     * dann addieren: Auch INT32_MIN/MAX koennen dabei nicht ueberlaufen. */
    GUI_ScopePlot(scope, (uint16_t)(value + amplitude));
}

void GUI_ScopePlot(GUI_Scope_t *scope, uint16_t value)
{
    uint8_t next;
    uint8_t y;
    if (scope == NULL || !scope->ready) { return; }
    if (value > scope->maximum) { value = scope->maximum; }
    /* OLED-Y waechst nach unten: skalieren und anschliessend umkehren.
     * uint32_t verhindert einen Ueberlauf bei grossen uint16_t-Messwerten. */
    y = (uint8_t)((scope->pages * 8U - 1U) -
        ((uint32_t)value * (scope->pages * 8U - 1U)) / scope->maximum);
    next = (uint8_t)(scope->next + 1U);
    if (next >= scope->width) { next = 0U; }
    for (uint8_t p = 0U; p < scope->pages; ++p) {
        uint8_t data[2];
        data[0] = GUI_ScopeBackground(scope, scope->next, p);
        if (p == y / 8U) { data[0] |= (uint8_t)(1U << (y % 8U)); }
        data[1] = (uint8_t)(GUI_ScopeBackground(scope, next, p) | 0x55U);
        OLED_Set_Pos((uint8_t)(scope->x + scope->next),
                     (uint8_t)(scope->first_page + p));
        if (next != 0U) {
            /* Zwei Nachbarspalten in einer I2C-Datenuebertragung. */
            OLED_WriteDataS(data, 2U);
        } else {
            OLED_WriteDataS(data, 1U);
            OLED_Set_Pos(scope->x, (uint8_t)(scope->first_page + p));
            OLED_WriteDataS(&data[1], 1U);
        }
    }
    scope->next = next;
}
