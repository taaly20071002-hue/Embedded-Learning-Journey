/**************************************匠芯智嵌|版权所有***********************************
										     声 明
    本项目代码仅供个人学习使用，可以自由移植修改，但必须保留此声明信息。
    移植过程中出现不可估量的BUG，匠芯智嵌不负任何责任。请勿商用！

* 程序版本：V1.0.0
* 程序日期：2025.9.1
* 版权所有：济南匠芯智嵌电子科技有限公司
*******************************************************************************************/


#include "oled.h"
#include "oledfont.h"


/**
 * @brief 初始化I2C总线所需的GPIO引脚配置（软件I2C实现）
 * @param 无
 * @return 无
 */
void SOFT_I2C_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    // SCL配置为开漏输出（符合I2C规范）
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  // 开漏输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    Delay_Nms(50); // 等待IIC总线GPIO初始化完成
    
    // 为确保总线为空闲状态，初始化时需要将两根总线拉高
    SCL_HIGH; 
    SDA_HIGH;
   
}

/**
 * @brief 提供I2C总线操作所需的基础延时（指令级延时）
 * @param 无
 * @return 无
 * @note 延时精度依赖CPU主频，需根据实际时钟调整
 */
void IIC_Delay(void)
{
    uint8_t i;
    for (i = 0; i < 10; i++)
     ;
}

/**
 * @brief 产生I2C起始信号（START Condition）
 * @param 无
 * @return 无
 * @details SCL高电平时，SDA从高→低
 */
void Soft_I2C_Start(void) {
    SDA_HIGH;  // 先拉高SDA
    SCL_HIGH;  // 再拉高SCL
    SDA_LOW;   // SCL高电平时拉低SDA，产生起始信号
    SCL_LOW;   // 最后拉低SCL，准备传输数据
}
/**
 * @brief 产生I2C停止信号（STOP Condition）
 * @param 无
 * @return 无
 * @details SCL高电平时，SDA从低→高
 */
void Soft_I2C_Stop(void) {
    SDA_LOW;   // 先拉低SDA
    SCL_HIGH;  // 再拉高SCL
    SDA_HIGH;  // SCL高电平时拉高SDA，产生停止信号
}

/**
 * @brief 向I2C总线发送1字节数据（MSB First）
 * @param data 待发送的数据
 * @return 无
 * @note 发送后不检查ACK，需显式调用接收ACK函数
 */
void Soft_I2C_WriteByte(uint8_t data) {
    uint8_t i;
    
    for (i = 0; i < 8; i++) {
        if(data & 0x80){ // 高位在前
            SDA_HIGH;
        }else{
            SDA_LOW;  
        }              
        data <<= 1;
        SCL_HIGH;     // 拉高SCL锁存数据
        SCL_LOW;      // 拉低SCL准备下一位
    }
//    // 接收从机应答
//    ack = Soft_I2C_ReceiveACK();
//    return ack;

}
/**
 * @brief 从I2C总线读取1字节数据（MSB First）
 * @param 无
 * @return 读取到的字节数据
 * @note 读取前需释放SDA线（置高电平）
 */
uint8_t Soft_I2C_ReadByte(void) {
    uint8_t i, byte = 0;
    
	SDA_HIGH; // 释放 SDA 线，将其置高电平，以便接收数据
    // 循环8次，逐位接收数据
    for (i = 0; i < 8; i++) {
        byte <<= 1;    // 将字节左移一位，准备接收下一位数据
        SCL_HIGH;    // 将 SCL 拉高，在 SCL 高电平时读取数据
        if (SDA_READ) {
            byte |= 0x01;   // 如果读取到 SDA 为高电平，将字节的最低位置 1
        }
        SCL_LOW;// 将 SCL 拉低，准备接收下一位数据
    }

    return byte;
}

/**
 * @brief 发送应答信号（ACK）
 * @param 无
 * @return 无
 * @details SCL高电平期间保持SDA为低
 */
void Soft_I2C_SendACK(void) {
    SDA_LOW;   // 拉低SDA表示ACK
    SCL_HIGH;  // 拉高SCL完成应答
    SCL_LOW;   // 拉低SCL准备下一次操作
}
/**
 * @brief 发送非应答信号（NACK）
 * @param 无
 * @return 无
 * @details SCL高电平期间保持SDA为高
 */
void Soft_I2C_SendNACK(void) {
    SDA_HIGH;  // 拉高SDA表示NACK
    SCL_HIGH;  // 拉高SCL完成非应答
    SCL_LOW;   // 拉低SCL准备下一次操作
}
/**
 * @brief 检测从设备应答信号
 * @param 无
 * @return 0-收到ACK | 1-收到NACK
 * @note 应在主设备发送地址/数据后调用
 */
uint8_t Soft_I2C_ReceiveACK(void) {
    SDA_HIGH;          // 释放SDA总线，等待从机应答
    SCL_HIGH;          // 拉高SCL读取应答信号
    uint8_t ack = SDA_READ; // 读取SDA电平，低电平为ACK
    SCL_LOW;           // 拉低SCL准备下一次操作
    return ack;          // 返回应答状态（1=ACK，0=NACK）
}

/**
 * @brief 向OLED设备发送单字节（命令或数据）
 * @param addr 设备I2C地址
 * @param data 待发送字节
 * @param cmd  类型标识（0=命令，非0=数据）
 * @return 无
 */
void OLED_WriteByte(uint8_t addr, uint8_t data, uint8_t cmd) {
    // 产生I2C起始信号
    Soft_I2C_Start();
    // 发送OLED设备的地址
    Soft_I2C_WriteByte(addr);
    while(Soft_I2C_ReceiveACK());

    // 根据cmd的值决定发送的是命令还是数据的标识字节
    Soft_I2C_WriteByte(cmd ? 0x40 : 0x00);
    while(Soft_I2C_ReceiveACK());

    // 发送实际的数据
    Soft_I2C_WriteByte(data);
    while(Soft_I2C_ReceiveACK());

    // 产生I2C停止信号
    Soft_I2C_Stop();
}

/**
 * @brief 向OLED发送命令字节（封装函数）
 * @param cmd 命令字节
 * @return 无
 */
void OLED_WriteCmd(uint8_t cmd) {
    // 调用OLED_WriteByte函数发送命令
    OLED_WriteByte(OLED_ADDR, cmd, 0);
}

/**
 * @brief 向OLED发送数据字节（封装函数）
 * @param data 数据字节
 * @return 无
 */
void OLED_WriteData(uint8_t data) {
    // 调用OLED_WriteByte函数发送数据
    OLED_WriteByte(OLED_ADDR, data, 1);
}

/**
 * @brief OLED显示屏初始化配置
 * @param 无
 * @return 无
 * @note 初始化命令序列需严格按数据手册时序，包含硬件初始化命令和清屏操作
 */
void OLED_Init(void)
{
    SOFT_I2C_GPIO_Config();
    // 设置显示打开/关闭
    OLED_WriteCmd(0xAE);
    // 设置对比度
    OLED_WriteCmd(0x81);
    OLED_WriteCmd(0xFF);
    // 使能全屏显示
    OLED_WriteCmd(0xA4);
    // 设置显示模式
    OLED_WriteCmd(0xA6);
    // 滚动使能/失能
    OLED_WriteCmd(0x2E);
    //连续水平滚动设置
    OLED_WriteCmd(0x26);
    // 虚拟字节
    OLED_WriteCmd(0x00);
    // 设置滚动起始页地址 
    OLED_WriteCmd(0x00);
    // 设置滚动间隔 
    OLED_WriteCmd(0x03);
    // 设置滚动结束地址
    OLED_WriteCmd(0x07);
    // 虚拟字节 
    OLED_WriteCmd(0x00);
    OLED_WriteCmd(0xFF);
    // 双字节命令:寄存器寻址模式
    OLED_WriteCmd(0x20);
    // 页寻址模式
    OLED_WriteCmd(0x10);
    // 单字节命令:设置页寻址的起始页地址
    OLED_WriteCmd(0xB0);
    // 单字节命令:设置页寻址的起始列地址低位
    OLED_WriteCmd(0x00);
    // 单字节命令:设置页寻址的起始列地址高位
    OLED_WriteCmd(0x10);
    // 设置显示开始线
    OLED_WriteCmd(0x40);
    // 设置列重映射
    OLED_WriteCmd(0xA1);
    // 设置多路复用比
    OLED_WriteCmd(0xA8);
    OLED_WriteCmd(0x3F);
    // 设置COM输出扫描方向,从下往上扫描
    OLED_WriteCmd(0xC8);
    // 设置COM显示偏移量(不偏移)
    OLED_WriteCmd(0xD3);
    OLED_WriteCmd(0x00);
    // 配置COM重映射
    OLED_WriteCmd(0xDA);
    OLED_WriteCmd(0x12);
    // 设置预充期
    OLED_WriteCmd(0xD9);
    OLED_WriteCmd(0x22);
    // 设置0.77xVcc取消选择电平
    OLED_WriteCmd(0xDB);
    OLED_WriteCmd(0x20);
    // 设置电荷泵
    OLED_WriteCmd(0x8d);
    OLED_WriteCmd(0x14);
    OLED_WriteCmd(0xAF);
    
    // 清空屏幕
    OLED_Clear();
   
}

/**
 * @brief 设置显示起始坐标（列+页）
 * @param x 列地址(0-127)
 * @param y 页地址(0-7)（每页8行）
 * @return 无
 */
void OLED_SetPos(unsigned char x, unsigned char y) // 设置起始点坐标
{
    // 设置当前页的地址
    OLED_WriteCmd(0xB0 + y);
    // 设置列地址的低4位
    OLED_WriteCmd((x & 0x0F) | 0x00);
    // 设置列地址的高4位
    OLED_WriteCmd((x >> 4) | 0x10);
}
/**
 * @brief 全屏填充指定数据
 * @param fill_data 填充模式(0x00=全灭, 0xFF=全亮)
 * @return 无
 */
void OLED_Fill(unsigned char fill_data) // 全屏填充
{
    unsigned char m, n;
    for (m = 0; m < 8; m++)
    {
        OLED_WriteCmd(0xB0 + m); // page0-page1
        OLED_WriteCmd(0x00);     // low column start address
        OLED_WriteCmd(0x10);     // high column start address
        for (n = 0; n < 128; n++)
        {
            OLED_WriteData(fill_data);
        }
    }
}

/**
 * @brief 清屏（全暗）
 * @param None
 * @return 无
 */
void OLED_Clear(void) // 清屏
{
    OLED_Fill(0x00);
}
/**
 * @brief  清除指定页的内容
 * @param  page: 要清除的页号（0~7）
 * @retval 无
 */
void OLED_ClearPage(uint8_t page) {
    if (page >= 8) return; // 页号范围检查
    
    // 设置页地址
    OLED_WriteCmd(0xB0 + page);
    // 设置列地址起始为0
    OLED_WriteCmd(0x00); // 低列地址
    OLED_WriteCmd(0x10); // 高列地址
    
    // 将该页的128列全部写0
    for (uint8_t x = 0; x < 128; x++) {
        OLED_WriteData(0x00);
    }
}
/**
 * @brief 按字体尺寸清除行区域
 * @param y 起始行(0-7)
 * @param font_size 字体尺寸(FONT_SIZE_8/16)
 * @return 无
 */
void OLED_ClearByFont(uint8_t y, uint8_t font_size) {
    // 计算需要清除的页数
    uint8_t pages = (font_size == FONT_SIZE_16) ? 2 : 1;
    
    // 边界检查
    if(y >= 8 || (y + pages) > 8) return;

    // 逐页清除
    for(uint8_t i=0; i<pages; i++){
        OLED_ClearPage(y + i);
    }
}
/**
 * @brief 按字体尺寸清除矩形区域
 * @param x_start 起始列(0-127)
 * @param x_end 结束列
 * @param y 起始页(0-7)
 * @param font_size 字体尺寸
 * @return 无
 */
void OLED_ClearAreaByFont(uint8_t x_start, uint8_t x_end, uint8_t y, uint8_t font_size)
{
    // 参数有效性检查
    if(x_start >= OLED_WIDTH || x_end >= OLED_WIDTH || x_start > x_end) return;
    if(y >= 8) return;

    // 计算需要清除的页数
    uint8_t pages = (font_size == FONT_SIZE_16) ? 2 : 1;
    if((y + pages) > OLED_PAGES) return;

    for(uint8_t page = 0; page < pages; page++) {
        // 设置当前页地址
        OLED_WriteCmd(0xB0 + y + page);
        
        // 设置列地址范围
        OLED_WriteCmd(0x00 | (x_start & 0x0F)); // 列地址低4位
        OLED_WriteCmd(0x10 | ((x_start >> 4) & 0x0F)); // 列地址高4位

        // 清除指定列范围
        for(uint8_t x = x_start; x <= x_end; x++) {
            OLED_WriteData(0x00);
        }
    }
}

/**
 * @brief 显示ASCII字符
 * @param x X坐标
 * @param y Y坐标
 * @param chr ASCII字符
 * @param size 字体尺寸
 * @return 无
 */
void OLED_ShowChar(uint8_t x, uint8_t y, char chr, uint8_t size) {
    static const uint8_t* font;
    // 计算字体的高度（以页为单位）
    uint8_t font_height = size / 8 + (size % 8 ? 1 : 0);
    // 计算字体的宽度
    uint8_t font_width;

    // 根据字体大小设置宽度和选择对应的字库
    if (size == FONT_SIZE_8) {
        // 12x6 字体
        font_width = 6;
        font = &F6x8[(chr - 32)*6];
    } else if (size == FONT_SIZE_16) {
        // 16x8 字体
        font_width = 8;
        font = &F8X16[(chr - 32)*16];
    } else {
        return;
    }
    for (uint8_t row = 0; row < font_height; row++) {
        // 设置显示位置到当前行
        OLED_SetPos(x, y + row);
        // 循环处理字体的每一列
        for (uint8_t col = 0; col < font_width; col++) {
            // 从字库中读取数据并发送到OLED显存中
            OLED_WriteData(font[row * font_width + col]);
        }
    }
}    
/**
 * @brief 显示定长数字
 * @param x X坐标
 * @param y Y坐标
 * @param num 待显示数字
 * @param len 显示位数（自动补零）
 * @param size 字体尺寸
 * @return 无
 */
void OLED_ShowString(uint8_t x, uint8_t y, const char* str, uint8_t size) {
    // 循环处理字符串中的每个字符
    while (*str) {
        // 显示当前字符
        OLED_ShowChar(x, y, *str++, size);
        // 计算下一个字符的起始位置
        if(size == FONT_SIZE_16){
            x += size / 2;
        }
        else if(size == FONT_SIZE_8){
            x += size - 2;
        }
        // 判断是否超出屏幕宽度，如果超出则换行
        if (x > OLED_WIDTH - size / 2) {
            x = 0;
            y += size / 8 + (size % 8 ? 1 : 0);
        }
    }
}

/**
 * @brief 显示16×16中文字符
 * @param x X坐标
 * @param y Y坐标
 * @param n 字库索引号
 * @return None
 * @details 使用F16x16Ch字库，需分两次写入上下两页数据
 */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size) {
    char buf[16];
    // 将数字格式化为指定长度的字符串
    snprintf(buf, sizeof(buf), "%0*d", len, num);
    // 显示格式化后的字符串
    OLED_ShowString(x, y, buf, size);
}

/**
 * @brief OLED格式化输出（类printf）
 * @param x X坐标
 * @param y Y坐标
 * @param size 字体尺寸
 * @param fmt 格式化字符串
 * @return 无
 */
void OLED_ShowCN(unsigned char x, unsigned char y, unsigned char n)
{
    uint8_t wm = 0;
    uint16_t adder = 32 * n;
    OLED_SetPos(x, y);
    for (wm = 0; wm < 16; wm++)
    {
        OLED_WriteData(F16x16Ch[adder]);
        adder += 1;
    }
    OLED_SetPos(x, y + 1);
    for (wm = 0; wm < 16; wm++)
    {
        OLED_WriteData(F16x16Ch[adder]);
        adder += 1;
    }
}
/**
 * @brief OLED格式化输出（类printf）
 * @param x X坐标
 * @param y Y坐标
 * @param size 字体尺寸
 * @param fmt 格式化字符串
 * @return 无
 */
void OLED_Printf(uint8_t x, uint8_t y, uint8_t size, const char* fmt, ...) {
    char buf[64];                          // 定义缓冲区存储格式化后的字符串
    va_list args;                           // 定义可变参数列表
    
    va_start(args, fmt);                    // 初始化可变参数
    vsnprintf(buf, sizeof(buf), fmt, args); // 格式化字符串到缓冲区
    va_end(args);                           // 结束可变参数处理
    
    OLED_ShowString(x, y, buf, size);       // 调用字符串显示函数输出结果
}

/**
 * @brief 显示位图图像
 * @param x0 左上角X坐标
 * @param y0 左上角Y坐标
 * @param x1 右下角X坐标
 * @param y1 右下角Y坐标
 * @param BMP 位图数据数组
 * @return 无
 */
void OLED_DrawBMP(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char BMP[])
{
    uint16_t j = 0;
    uint8_t x, y;
    // 检查坐标是否有效
    if (x0 >= x1 || y0 >= y1) 
        return;
    // 遍历图片数组
    for (y = y0; y < y1; y++)
    {
        OLED_SetPos(x0, y); // 设置当前页的起始显示位置
        for (x = x0; x < x1; x++)
        {
            OLED_WriteData(BMP[j++]); // 写入位图数据，j也可以换成(y - y0) * (x1 - x0) + (x - x0)
        }
    }
}


