#include "return_codes.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum
{
	FLOAT32,
	FLOAT16
} NumberFormat;

struct float32
{
	uint16_t sign, p;
	uint32_t mantis;
};
struct float16
{
	uint16_t sign, p, mantis;
};

void argumentsErrorMessage()
{
	fprintf(stderr,
			"Wrong form of arguments.\n"
			"Required form <format> <rounding> <number> "
			"or <format> <rounding> <number1> <operation> <number2>");
}
int isFloatZero(uint16_t p, uint32_t mantis)
{
	if ((p == 0x0) && (mantis == 0x0))
	{
		return 1;
	}
	return 0;
}
int isHalfZero(uint16_t p, uint16_t mantis)
{
	if ((p == 0x0) && (mantis == 0x0))
	{
		return 1;
	}
	return 0;
}
int isFloatInf(uint16_t p, uint32_t mantis)
{
	if ((p == 0xff) && (mantis == 0x0))
	{
		return 1;
	}
	return 0;
}
int isHalfInf(uint16_t p, uint16_t mantis)
{
	if ((p == 0x1f) && (mantis == 0x0))
	{
		return 1;
	}
	return 0;
}
int isFloatNan(uint16_t p, uint32_t mantis)
{
	if ((p == 0xff) && (mantis != 0x0))
	{
		return 1;
	}
	return 0;
}
int isHalfNan(uint16_t p, uint16_t mantis)
{
	if ((p == 0x1f) && (mantis != 0x0))
	{
		return 1;
	}
	return 0;
}
unsigned int bit3(uint64_t x, int size)
{
	if (x == 0)
	{
		return 0;
	}
	int count = 1;
	uint64_t t = 1;
	for (int i = (size / 2); i > 0; i = i / 2)
	{
		if (x >= (t << i))
		{
			count += i;
			t <<= i;
		}
	}
	return count;
}

int floatToInt_32(const char* hexstring, struct float32* numberPointer)
{
	char* endPtr;
	uint32_t number = (uint32_t)strtol(hexstring, &endPtr, 0);
	if (endPtr == hexstring)
	{
		fprintf(stderr, "Can not read number");
		return ERROR_ARGUMENTS_INVALID;
	}
	uint16_t sign = (uint16_t)(number >> 31);
	uint16_t p = (uint16_t)((number << 1) >> (24));
	uint32_t mantis = ((number << 9) >> 9) << 1;
	*numberPointer = (struct float32){ sign, p, mantis };
	return 0;
}

int halfToInt_16(const char* hexstring, struct float16* numberPointer)
{
	char* endPtr;
	uint16_t number = (uint16_t)strtol(hexstring, &endPtr, 0);
	if (endPtr == hexstring)
	{
		fprintf(stderr, "Can not read number");
		return ERROR_ARGUMENTS_INVALID;
	}
	uint16_t sign = (uint16_t)(number >> 15);
	uint16_t p = (uint16_t)(((uint16_t)(number << 1) >> 11));
	uint16_t mantis = ((uint16_t)(((uint16_t)(number << 6)) >> 6)) << 2;
	*numberPointer = (struct float16){ sign, p, mantis };
	return 0;
}

void floatSum(void * a, void * b, void * res, NumberFormat format, int rounding)
{
	if (format == FLOAT32)
	{
		struct float32* first = (struct float32*)a;
		struct float32* second = (struct float32*)b;
		struct float32* result = (struct float32*)res;
		if (isFloatNan(first->p, first->mantis) || isFloatNan(second->p, second->mantis))
		{
			*result = (struct float32){ 1, 0xff, 0xffffff };
			return;
		}
		if (isFloatInf(second->p, second->mantis) || isFloatInf(first->p, first->mantis))
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0xff, 0x0 };
			return;
		}
		if (isFloatZero(second->p, second->mantis) || isFloatZero(first->p, first->mantis))
		{
			if (isFloatZero(second->p, second->mantis) && isFloatZero(first->p, first->mantis))
			{
				*result = (struct float32){ 0, 0, 0 };
				return;
			}
			*result = (struct float32){ (first->sign ^ second->sign), first->p + second->p, first->mantis + second->mantis };
			return;
		}
		if ((first->p) > (second->p))
		{
			struct float32* temp = first;
			first = second;
			second = temp;
		}
		unsigned int firstMantis = (((first->mantis) >> 1) | 0x00800000);
		if (((second->p) - (first->p)) >= 24)
		{
			firstMantis = 0;
		}
		else
		{
			firstMantis = firstMantis >> ((second->p) - (first->p));
		}
		unsigned int secondMantis = (second->mantis >> 1) | 0x00800000;
		unsigned int sign = 0;
		if ((first->sign == 1) & (second->sign == 1))
		{
			sign = 1;
		}
		unsigned int c;
		if ((first->sign == 0) & (second->sign == 1))
		{
			c = firstMantis - secondMantis;
		}
		else if ((first->sign == 1) & (second->sign == 0))
		{
			c = secondMantis - firstMantis;
		}
		else
		{
			c = firstMantis + secondMantis;
		}
		unsigned int resultP;
		unsigned int shift = bit3(c, 32);
		if (shift > 24)
		{
			c = c & 0x00ffffff;
			c = ((c >> 1) << 1);
			resultP = second->p + 1;
		}
		else
		{
			c = (c << (25 - shift)) & 0x00ffffff;
			c = ((c >> 1) << 1);
			resultP = second->p;
		}
		*result = (struct float32){ sign, resultP, c };
	}
	else if (format == FLOAT16)
	{
		struct float16* first = (struct float16*)a;
		struct float16* second = (struct float16*)b;
		struct float16* result = (struct float16*)res;
		if (isHalfNan(first->p, first->mantis) || isHalfNan(second->p, second->mantis))
		{
			*result = (struct float16){ 1, 0x1f, 0xffff };
			return;
		}
		if (isHalfInf(second->p, second->mantis) || isHalfInf(first->p, first->mantis))
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0x1f, 0x0 };
			return;
		}
		if (isHalfZero(second->p, second->mantis) || isHalfZero(first->p, first->mantis))
		{
			if ((isHalfZero(second->p, second->mantis) && isHalfZero(first->p, first->mantis)))
			{
				*result = (struct float16){ 0, 0, 0 };
				return;
			}

			*result = (struct float16){ (first->sign ^ second->sign), first->p + second->p, first->mantis + second->mantis };
			return;
		}
		if ((first->p) > (second->p))
		{
			struct float16* temp = first;
			first = second;
			second = temp;
		}
		uint16_t firstMantis = (((first->mantis) >> 1) | 0x0800);
		if (((second->p) - (first->p)) >= 12)
		{
			firstMantis = 0;
		}
		uint16_t secondMantis = (second->mantis >> 1) | 0x0800;
		unsigned int sign = 0;
		if ((first->sign == 1) & (second->sign == 1))
		{
			sign = 1;
		}
		uint16_t c;
		if ((first->sign == 0) & (second->sign == 1))
		{
			c = firstMantis - secondMantis;
		}
		else if ((first->sign == 1) & (second->sign == 0))
		{
			c = secondMantis - firstMantis;
		}
		else
		{
			c = firstMantis + secondMantis;
		}
		uint16_t resultP;
		unsigned int shift = bit3(c, 32);
		if (shift > 12)
		{
			c = c & 0x0fff;
			c = ((c >> 1) << 1);
			resultP = second->p + 1;
		}
		else
		{
			c = (c << (13 - shift)) & 0x0fff;
			c = ((c >> 1) << 1);
			resultP = second->p;
		}
		*result = (struct float16){ sign, resultP, c };
	}
}

void floatMultiplication(void * a, void * b, void * res, NumberFormat format, int rounding)
{
	if (format == FLOAT32)
	{
		struct float32* first = (struct float32*)a;
		struct float32* second = (struct float32*)b;
		struct float32* result = (struct float32*)res;
		if (isFloatNan(first->p, first->mantis) || isFloatNan(second->p, second->mantis))
		{
			*result = (struct float32){ 1, 0xff, 0xffffff };
			return;
		}
		if ((isFloatZero(second->p, second->mantis) || isFloatZero(first->p, first->mantis)) &&
			(isFloatInf(second->p, second->mantis) || isFloatInf(first->p, first->mantis)))
		{
			*result = (struct float32){ 1, 0xff, 0xffffff };
			return;
		}
		if (isFloatInf(second->p, second->mantis) || isFloatInf(first->p, first->mantis))
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0xff, 0x0 };
			return;
		}
		if (isFloatZero(second->p, second->mantis) || isFloatZero(first->p, first->mantis))
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		unsigned int resultP = (((first->p) + (second->p)) - 127);
		uint32_t denorm = 0xffff;
		uint32_t firstDenorm = 24, secondDenorm = 24;
		if ((first->p) + (second->p) <= 127)
		{
			if (((first->p) + (second->p)) < 105)
			{
				*result = (struct float32){ (first->sign ^ second->sign), 0x0, 0x0 };
				return;
			}
			resultP = 0x00;
			denorm = 127 - (first->p + second->p);
		}
		else if (first->p == 0 || second->p == 0)
		{
			resultP = (((first->p) + (second->p)) - 126);
			if (first->p == 0)
			{
				firstDenorm = bit3(first->mantis, 32);
				resultP -= 25 - firstDenorm;
			}
			else
			{
				secondDenorm = bit3(second->mantis, 32);
				resultP -= 25 - secondDenorm;
			}
		}
		else if (resultP >= 0xff)
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0xfe, 0xfffffe };
			return;
		}
		unsigned int firstMantis, secondMantis;
		if (firstDenorm != 24)
		{
			firstMantis = first->mantis << (24 - firstDenorm);
		}
		else
		{
			firstMantis = ((first->mantis >> 1) | 0x00800000);
		}
		if (secondDenorm != 24)
		{
			secondMantis = second->mantis << (24 - secondDenorm);
		}
		else
		{
			secondMantis = (((second->mantis >> 1)) | 0x00800000);
		}
		uint64_t mantissa = (((uint64_t)firstMantis) * (uint64_t)(secondMantis));
		unsigned int shift = bit3(mantissa, 64);
		mantissa = mantissa >> (shift - 25);
		if (denorm != 0xffff)
		{
			mantissa = mantissa >> (denorm + 1);
			if (((first->mantis & 0x800000) == 0x800000) | ((second->mantis & 0x800000) == 0x800000))
			{
				mantissa = mantissa << 1;
			}
			*result = (struct float32){ (first->sign ^ second->sign), resultP, (uint32_t)mantissa };
			return;
		}
		mantissa = mantissa & 0xfffffeffffff;
		mantissa = (mantissa >> 1) << 1;
		if (shift == 49)
		{
			resultP--;
		}
		else if (shift == 48)
		{
			resultP++;
		}

		*result = (struct float32){ (first->sign ^ second->sign), resultP, (uint32_t)mantissa };
	}
	else if (format == FLOAT16)
	{
		struct float16* first = (struct float16*)a;
		struct float16* second = (struct float16*)b;
		struct float16* result = (struct float16*)res;
		if (isHalfNan(first->p, first->mantis) || isHalfNan(second->p, second->mantis))
		{
			*result = (struct float16){ 1, 0x1f, 0xff };
			return;
		}
		if ((isHalfZero(second->p, second->mantis) || isHalfZero(first->p, first->mantis)) &&
			(isHalfInf(second->p, second->mantis) || isHalfInf(first->p, first->mantis)))
		{
			*result = (struct float16){ 1, 0x1f, 0xff };
			return;
		}
		if (isHalfInf(second->p, second->mantis) || isHalfInf(first->p, first->mantis))
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0x1f, 0x0 };
			return;
		}
		if (isHalfZero(second->p, second->mantis) || isHalfZero(first->p, first->mantis))
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		unsigned int resultP = (((first->p) + (second->p)) - 15);
		if ((first->p) + (second->p) <= 15)
		{
			if (((first->p) + (second->p)) < 6)
			{
				*result = (struct float16){ (first->sign ^ second->sign), 0x0, 0x0 };
				return;
			}
			resultP = 0x00;
		}
		else if (resultP >= 0x1f)
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0xfe, 0xffe };
			return;
		}
		unsigned int firstMantis, secondMantis;
		firstMantis = ((first->mantis >> 2) | 0x0400);
		secondMantis = (((second->mantis >> 2)) | 0x0400);
		uint32_t mantissa = (uint32_t)(((uint32_t)firstMantis) * ((uint32_t)(secondMantis)));
		unsigned int shift = bit3(mantissa, 32);
		uint32_t r = ((mantissa << (32 - shift + 12)) >> (32 - shift + 12));
		mantissa = ((mantissa >> ((32 - shift))) << (shift)) >> (shift - 1);
		if (rounding == 0)
		{
			mantissa = (mantissa >> 2) << 2;
		}
		mantissa = (mantissa >> 2) << 2;
		if (shift == 23)
		{
			resultP--;
		}
		else if (shift == 22)
		{
			resultP++;
		}

		*result = (struct float16){ (first->sign ^ second->sign), resultP, (uint16_t)mantissa };
	}
}

void floatDivision(void * a, void * b, void * res, NumberFormat format, int rounding)
{
	if (format == FLOAT32)
	{
		struct float32* first = (struct float32*)a;
		struct float32* second = (struct float32*)b;
		struct float32* result = (struct float32*)res;
		if (isFloatNan(first->p, first->mantis) || isFloatNan(second->p, second->mantis))
		{
			*result = (struct float32){ 1, 0xff, 0xffffff };
			return;
		}
		if (isFloatZero(second->p, second->mantis))
		{
			if (isFloatInf(first->p, first->mantis))
			{
				*result = (struct float32){ (first->sign ^ second->sign), 0xff, 0x0 };
				return;
			}
			if (isFloatZero(first->p, first->mantis))
			{
				*result = (struct float32){ 1, 0xff, 0xffffff };
				return;
			}
			*result = (struct float32){ (first->sign ^ second->sign), 0xff, 0x0 };
			return;
		}
		if (isFloatZero(first->p, first->mantis))
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		if (isFloatInf(first->p, first->mantis))
		{
			if (isFloatInf(second->p, second->mantis))
			{
				*result = (struct float32){ 1, 0xff, 0xffffff };
				return;
			}
			*result = (struct float32){ (first->sign ^ second->sign), 0xff, 0x0 };
			return;
		}
		if (isFloatInf(second->p, second->mantis))
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		if ((first->p + 127) < second->p)
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		unsigned int resultP = (((first->p) - (second->p)) + 127);
		if (resultP >= 0xff)
		{
			*result = (struct float32){ (first->sign ^ second->sign), 0xfe, 0xfffffe };
			return;
		}
		unsigned int firstMantis = (((first->mantis) >> 1) | 0x00800000);
		unsigned int secondMantis = (second->mantis >> 1) | 0x00800000;
		uint32_t mantissa = (uint32_t)(((uint64_t)firstMantis << 24) / (uint64_t)(secondMantis));
		unsigned int shift = bit3(mantissa, 32);
		if (shift > 24)
		{
			mantissa = mantissa & 0x00ffffff;
			mantissa = ((mantissa >> 1) << 1);
		}
		else
		{
			mantissa = (mantissa << (25 - shift)) & 0x00ffffff;
			mantissa = ((mantissa >> 1) << 1);
			resultP = (resultP - 1) % 256;
		}
		//	if (mantissa >= (uint64_t)0x800000) {
		//		mantissa >>= 1;
		//		resultP++;
		//	}
		*result = (struct float32){ (first->sign ^ second->sign), resultP, mantissa };
	}
	else if (format == FLOAT16)
	{
		struct float16* first = (struct float16*)a;
		struct float16* second = (struct float16*)b;
		struct float16* result = (struct float16*)res;
		if (isHalfNan(first->p, first->mantis) || isHalfNan(second->p, second->mantis))
		{
			*result = (struct float16){ 1, 0x1f, 0xffff };
			return;
		}
		if (isHalfZero(second->p, second->mantis))
		{
			if (isHalfInf(first->p, first->mantis))
			{
				*result = (struct float16){ (first->sign ^ second->sign), 0x1f, 0x0 };
				return;
			}
			if (isHalfZero(first->p, first->mantis))
			{
				*result = (struct float16){ 1, 0x1f, 0xffff };
				return;
			}
			*result = (struct float16){ (first->sign ^ second->sign), 0x1f, 0x0 };
			return;
		}
		if (isHalfZero(first->p, first->mantis))
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		if (isHalfInf(first->p, first->mantis))
		{
			if (isHalfInf(second->p, second->mantis))
			{
				*result = (struct float16){ 1, 0x1f, 0xfff };
				return;
			}
			*result = (struct float16){ (first->sign ^ second->sign), 0x1f, 0x0 };
			return;
		}
		if (isHalfInf(second->p, second->mantis))
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		if ((first->p + 15) < second->p)
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0x0, 0x0 };
			return;
		}
		uint16_t resultP = (((first->p) - (second->p)) + 16);
		if (resultP >= 0x1f)
		{
			*result = (struct float16){ (first->sign ^ second->sign), 0xfe, 0xfffe };
			return;
		}
		uint16_t firstMantis = (((first->mantis) >> 1) | 0x0800);
		uint16_t secondMantis = (second->mantis >> 1) | 0x0800;
		uint16_t mantissa = (uint16_t)(((uint32_t)firstMantis << 12) / (uint32_t)(secondMantis));
		unsigned int shift = bit3(mantissa, 16);
		if (shift > 12)
		{
			mantissa = mantissa & 0x0fff;
			mantissa = ((mantissa >> 1) << 1);
		}
		else
		{
			mantissa = (mantissa << (13 - shift)) & 0x0fff;
			mantissa = ((mantissa >> 1) << 1);
			resultP = (resultP - 1) % 32;
		}
		//	if (mantissa >= (uint64_t)0x800000) {
		//		mantissa >>= 1;
		//		resultP++;
		//	}
		*result = (struct float16){ (first->sign ^ second->sign), resultP, mantissa };
	}
}
void floatSub (void * a, void * b, void * res, NumberFormat format, int rounding)
{
	if (format == FLOAT32)
	{
		struct float32* first = (struct float32*)a;
		struct float32* second = (struct float32*)b;
		struct float32* result = (struct float32*)res;
		second->sign = ~(second->sign);
		floatSum(first, second, result, format, rounding);
	}
	else if (format == FLOAT16)
	{
		struct float16* first = (struct float16*)a;
		struct float16* second = (struct float16*)b;
		struct float16* result = (struct float16*)res;
		second->sign = ~second->sign;
		floatSum(first, second, result, format, rounding);
	}
}

void numberToString(void* num, NumberFormat format)
{
	if (format == FLOAT32)
	{
		struct float32* number = (struct float32*)num;
		if (number->p == 0xff)
		{
			if (number->mantis == 0x0)
			{
				if (number->sign == 1)
				{
					printf("-");
				}
				printf("inf");
				return;
			}
			printf("nan");
			return;
		}
		if (number->sign == 1)
		{
			printf("-");
		}
		if ((number->mantis == 0) && (number->p == 0))
		{
			printf("0x0.000000p+0");
			return;
		}
		else
		{
			printf("0x1.");
		}
		if (number->p == 0)
		{
			unsigned int shift = bit3(number->mantis, 32);
			printf("%0*x", 6, (number->mantis << (8 + (25 - shift))) >> (8));
			printf("p-%d", 126 + ((25 - shift)));
			return;
		}
		printf("%0*x", 6, number->mantis);
		if ((int)(number->p) - 127 < 0)
		{
			printf("p%d", number->p - 127);
		} else
		{
			printf("p+%d", number->p - 127);
		}
	}
	else if (format == FLOAT16)
	{
		struct float16* number = (struct float16*)num;
		if (number->p == 0x1f)
		{
			if (number->mantis == 0x0)
			{
				if (number->sign == 1)
				{
					printf("-");
				}
				printf("inf");
				return;
			}
			printf("nan");
			return;
		}
		if (number->sign == 1)
		{
			printf("-");
		}
		if ((number->mantis == 0) && (number->p == 0))
		{
			printf("0x0.000p+0");
			return;
		}
		else
		{
			printf("0x1.");
		}
		if (number->p == 0)
		{
			unsigned int shift = bit3(number->mantis, 16);
			printf("%0*x", 3, (uint16_t)((uint16_t)number->mantis << (17 - shift)) >> (4));
			printf("p-%d", 15 + ((12 - shift)));
			return;
		}
		printf("%0*x", 3, number->mantis);
		if (number->p - 15 < 0)
		{
			printf("p%d", number->p - 15);
		}
		else
		{
			printf("p+%d", number->p - 15);
		}
	}
}

int performOperation(void* first, void* second, void* result, char operation, NumberFormat format, int rounding)
{
		switch (operation)
		{
		case '+':
			floatSum(first, second, result, format, rounding);
			break;
		case '-':
			floatSub(first, second, result, format, rounding);
			break;
		case '*':
			floatMultiplication(first, second, result, format, rounding);
			break;
		case '/':
			floatDivision(first, second, result, format, rounding);
			break;
		default:
			argumentsErrorMessage();
			return ERROR_ARGUMENTS_INVALID;
			break;
		}
		return 0;
}

int main(int argc, char* argv[])
{
	if ((argc != 4) && (argc != 6))
	{
		argumentsErrorMessage();
		return ERROR_ARGUMENTS_INVALID;
	}
	char *endPtr;
	uint32_t rounding = (uint32_t)strtol(argv[2], &endPtr, 10);
	if (endPtr == argv[2])
	{
		fprintf(stderr, "Can not read number");
		return ERROR_ARGUMENTS_INVALID;
	}
	if (rounding > 3)
	{
		argumentsErrorMessage();
		return ERROR_ARGUMENTS_INVALID;
	}
	NumberFormat format;
	if (argv[1][0] == 'f')
	{
		format = FLOAT32;
	}
	else if (argv[1][0] == 'h')
	{
		format = FLOAT16;
	}
	else
	{
		argumentsErrorMessage();
		return ERROR_ARGUMENTS_INVALID;
	}

	if (argc == 4)
	{
		if (format == FLOAT32)
		{
			struct float32 number;
			if (floatToInt_32(argv[3], &number) != 0)
				return ERROR_ARGUMENTS_INVALID;
			numberToString(&number, format);
		}
		else
		{
			struct float16 number;
			if (halfToInt_16(argv[3], &number) != 0)
				return ERROR_ARGUMENTS_INVALID;
			numberToString(&number, format);
		}
		return 0;
	}

	if (argc == 6)
	{
		void* first;
		void* second;
		void* operationResult;
		if (format == FLOAT32)
		{
			first = malloc(sizeof(struct float32));
			second = malloc(sizeof(struct float32));
			operationResult = malloc(sizeof(struct float32));
			if (floatToInt_32(argv[3], first) != 0)
				return ERROR_ARGUMENTS_INVALID;
			if (floatToInt_32(argv[5], second) != 0)
				return ERROR_ARGUMENTS_INVALID;
		}
		else
		{
			first = malloc(sizeof(struct float16));
			second = malloc(sizeof(struct float16));
			operationResult = malloc(sizeof(struct float16));
			if (halfToInt_16(argv[3], first) != 0)
				return ERROR_ARGUMENTS_INVALID;
			if (halfToInt_16(argv[5], second) != 0)
				return ERROR_ARGUMENTS_INVALID;
		}
		int error = performOperation(first, second, operationResult, argv[4][0], format, rounding);
		if (error != 0) {
			return error;
		}
		numberToString(operationResult, format);
		free(first);
		free(second);
		free(operationResult);
		return 0;
	}
}
