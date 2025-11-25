#include <reg52.h>
#include <stdlib.h>

#define uchar unsigned char
#define uint unsigned int

//操作按键组定义
sbit Left = P3 ^ 0;//左移按键
sbit Right = P3 ^ 1;//右移按键
sbit gun = P3 ^ 3;//射击按键

// 点阵模块接口定义
sbit DIO = P3 ^ 4;   // 串行数据输入
sbit S_CLK = P3 ^ 5; // 移位时钟
sbit R_CLK = P3 ^ 6; // 存储时钟

					 // 行选中掩码（第1行为0）
uchar code coorx[8] = { 0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE };
// 列点亮掩码（第1列为1）
uchar code coory[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };

//记录上一个全盘状态
uchar nowxState[8];
uchar new_yState[8];

//复制上一个全盘状态，用于向硬件输入状态
//为什么要重新弄一组数组呢，为了避免输入时移位操作破坏上一组状态
uchar copyState[8];

uchar xMask[8];
uchar yMask[8];
void getMark(uchar *x, uchar *y) {
	int i;
	for (i = 0; i < 8; i++) {
		*(x + i) = 0;
		*(y + i) = 0;
	}
}

// 蜜蜂图像，每行一个字节，每个bit表示该列是否有蜜蜂
uchar beeMap[8] = {0}; // 初始为空
uchar playerPos = 3;   // 玩家初始在第3列
bit gameOver = 0;

// 写入一个字节到点阵
void write(uchar state) {
	int i;
	for (i = 0; i < 8; i++) {
		DIO = (state & 0x80) ? 0 : 1;
		S_CLK = 1;
		S_CLK = 0;
		state <<= 1;
	}
}

// 点亮某一行某一列
void space(uint x, uint y) {
	R_CLK = 0;
	write(coory[y]);
	write(coorx[x]);
	R_CLK = 1;
}

// 延时函数
void delay(uint z) {
	uint x, y;
	for (x = z; x > 0; x--)
		for (y = 120; y > 0; y--);
}

// 刷新显示内容（包含蜜蜂和玩家）
void refreshDisplay() {
	uchar i;
	for (i = 1; i < 8; i++) {
		R_CLK = 0;
		write(beeMap[i]); // 显示蜜蜂（行1~7）
		write(coorx[i]);
		R_CLK = 1;
		delay(1);
	}
	// 显示玩家
	R_CLK = 0;
	write(coory[playerPos]); // 玩家在第0行
	write(coorx[0]);
	R_CLK = 1;
	delay(1);
}

// 键盘检测和处理
void scanKey() {
	if (Left == 0) {
		delay(5);
		if (Left == 0) {
			if (playerPos > 0) playerPos--;
			while (Left == 0);
		}
	}
	if (Right == 0) {
		delay(5);
		if (Right == 0) {
			if (playerPos < 7) playerPos++;
			while (Right == 0);
		}
	}
	if (gun == 0) {
		delay(5);
		if (gun == 0) {
			char i;
			for (i = 7; i >= 1; i--) {
				if (beeMap[i] & coory[playerPos]) {
					beeMap[i] &= ~coory[playerPos]; // 消灭本列最上方蜜蜂
					break;
				}
			}
			while (gun == 0);
		}
	}
}

// 蜜蜂整体下移一格
void moveBeesDown() {
	char i;
	for (i = 0; i < 7; i++) {
		beeMap[i] = beeMap[i + 1];
	}
	beeMap[7] = 0;

	// 在顶部随机生成一个蜜蜂（概率出现）
	if (rand() % 3 == 0) {
		beeMap[7] = coory[rand() % 8];
	}
}

// 检查游戏是否失败
void checkGameOver() {
	if (beeMap[0] != 0) { // 只要0行有任意一个蜜蜂就结束
		gameOver = 1;
	}
}

void main() {
	uint t = 0;
	while (1) {
		if (gameOver) {
			while (1) {
				R_CLK = 0;
				write(0xFF); // 全亮提示失败
				write(0x00);
				R_CLK = 1;
				delay(200);
				R_CLK = 0;
				write(0x00); // 全灭
				write(0xFF);
				R_CLK = 1;
				delay(200);
			}
		}
		
		refreshDisplay();   // 显示游戏画面
		scanKey();          // 按键扫描
		delay(10);          // 控速

		t += 10;
		if (t >= 500) {     // 每500ms周期
			moveBeesDown(); // 蜜蜂下落
			checkGameOver();// 是否失败
			t = 0;
		}
	}
}
