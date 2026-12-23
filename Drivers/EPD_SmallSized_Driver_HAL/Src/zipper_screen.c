/*/*
Driver for E-ink display screen on smart zipper
Created by Isaac Rounds
*/


/* ---- Includes ---- */
#include "zipper_screen.h"
#include "../../Images/fastupdate_src/FuPu_Data.h"
#include "../../Images/globalupdate_src/demoImageData.h"
#include "../../Images/Fonts/MainAltitude/MainAltitudeFont.h"
#include "../../Images/Fonts/MaximumAltitude/MaximumAltitude.h"
#include "../../Images/Fonts/MainTemp/MainTemp.h"
#include "../../Images/Fonts/SubTemp/SubTemp.h"
/* ---- Enums/Declares ---- */

#define EPD_WIDTH   200
#define EPD_HEIGHT  96
#define EPD_BUF_SIZE (EPD_WIDTH * EPD_HEIGHT / 8) // 2400 bytes

struct font_package_t {
	uint8_t height_px;
	uint8_t width_px;
	const uint8_t meter_symbol_height_px;
	const uint8_t meter_symbol_width_px;
	const uint8_t * const meter_bmp;
	const uint8_t foot_symbol_height_px;
	const uint8_t foot_symbol_width_px;
	const uint8_t * const foot_bmp;
	const uint8_t degree_symbol_height_px;
	const uint8_t degree_symbol_width_px;
	const uint8_t * const degree_bmp;
	const uint8_t * const negative_bmp;
	const uint8_t * const *font_link_list;
};

struct screen_state_t {
	int32_t altitude;
	int32_t max_altitude;
	int16_t temperature;
	int16_t max_temperature;
	int16_t min_temperature;
	uint8_t writes_since_global_refresh;
	bool is_imperial;
};

typedef enum {
	SLOT_BLANK = 0,
	SLOT_MINUS,
	SLOT_DIGIT
} alt_slot_type_t;

struct write_data {
	struct font_package_t font_package;
	uint8_t char_0_h_cord;
	uint8_t char_0_w_cord;
	bool unit_is_temp;
	int32_t value_to_write;
	int32_t old_value;
};

const uint8_t * const MainAltitude_digits[10] = {
    MainAltitude_0mainA,
    MainAltitude_1mainA,
    MainAltitude_2mainA,
    MainAltitude_3mainA,
    MainAltitude_4mainA,
    MainAltitude_5mainA,
    MainAltitude_6mainA,
    MainAltitude_7mainA,
    MainAltitude_8mainA,
    MainAltitude_9mainA,
};

const uint8_t * const SubAltitude_digits[10] = {
	_0SubA,
	_1SubA,
	_2SubA,
	_3SubA,
	_4SubA,
	_5SubA,
	_6SubA,
	_7SubA,
	_8SubA,
	_9SubA	
};

const uint8_t * const MainTemp_digits[10] = {
	MainTemp_0maintempA,
	MainTemp_1maintempA,
	MainTemp_2maintempA,
	MainTemp_3maintempA,
	MainTemp_4maintempA,
	MainTemp_5maintempA,
	MainTemp_6maintempA,
	MainTemp_7maintempA,
	MainTemp_8maintempA,
	MainTemp_9maintempA
};

const uint8_t * const SubTemp_digits[10] = {
	_0SubTemp,
	_1SubTemp,
	_2SubTemp,
	_3SubTemp,
	_4SubTemp,
	_5SubTemp,
	_6SubTemp,
	_7SubTemp,
	_8SubTemp,
	_9SubTemp
};

/* ---- Global variables---- */

static uint8_t EPD_FAST_CONSTANTS[5] = { EPD_SOFT_RESET, EPD_TSSET + 0x40, EPD_ACTIVE_TEMP, EPD_CDI, EPD_BORDER_SETTING };

struct font_package_t SubTemp_font = {
	.height_px = 9,
	.width_px = 8,
	.meter_symbol_height_px = 1,
	.meter_symbol_width_px = 1,
	.meter_bmp = MainTemp_negmaintempA,
	.foot_symbol_height_px = 1,
	.foot_symbol_width_px = 1,
	.foot_bmp = MainTemp_negmaintempA,
	.degree_symbol_height_px = 4,
	.degree_symbol_width_px = 4,
	.degree_bmp = SubTemp_degreeSymbol, 
	.negative_bmp = SubTemp_negativeSymbol,
	.font_link_list = SubTemp_digits
};

struct font_package_t MainTemp_font = {
	.height_px = 25,
	.width_px = 25,
	.meter_symbol_height_px = 1,
	.meter_symbol_width_px = 1,
	.meter_bmp = MainTemp_negmaintempA,
	.foot_symbol_height_px = 1,
	.foot_symbol_width_px = 1,
	.foot_bmp = MainTemp_negmaintempA,
	.degree_symbol_height_px = 7,
	.degree_symbol_width_px = 7,
	.degree_bmp = MainTemp_DegSymmaintempA, 
	.negative_bmp = MainTemp_negmaintempA,
	.font_link_list = MainTemp_digits
};

struct font_package_t SubAltitude_font = {
	.height_px = 14,
	.width_px = 14,
	.meter_symbol_height_px = 1,
	.meter_symbol_width_px = 1,
	.meter_bmp = SubAltitude_meterSymbol,
	.foot_symbol_height_px = 1,
	.foot_symbol_width_px = 1,
	.foot_bmp = SubAltitude_footSymbol,
	.degree_symbol_height_px = 3,
	.degree_symbol_width_px = 5,
	.degree_bmp = SubAltitude_degreeSymbol, // this actually links to junk, not used
	.negative_bmp = SubAltitude_negativeSymbol,
	.font_link_list = SubAltitude_digits
};

struct font_package_t MainAltitude_font = {
	.height_px = 30,
	.width_px = 35,
	.meter_symbol_height_px = 17,
	.meter_symbol_width_px = 11,
	.meter_bmp = MainAltitude_meterSymbol,
	.foot_symbol_height_px = 5,
	.foot_symbol_width_px = 11,
	.foot_bmp = MainAltitude_footSymbol,
	.degree_symbol_height_px = 7,
	.degree_symbol_width_px = 7,
	.degree_bmp = MainAltitude_degreeSymbol, // this actually links to junk, not used
	.negative_bmp = MainAltitude_negativeSymbol,
	.font_link_list = MainAltitude_digits
};

struct screen_state_t screen_state = {
	.altitude = 0,
	.max_altitude = 0,
	.temperature = 0,
	.max_temperature = 0,
	.min_temperature = 0,
	.writes_since_global_refresh = 0,
	.is_imperial = true
};
uint8_t frameBuf[EPD_BUF_SIZE] = {0};
ePaperDisplay_t epd;

/* ---- Private Function Declares ---- */
void write_over_value(struct write_data data, bool refresh, uint8_t max_num_digits);
/* ---- Public Function Definitions ---- */

void initialize_screen(SPI_HandleTypeDef *spi_handle, int16_t temp, int32_t alt)
{
	epd.spi = spi_handle;

	// CubeMX pin and port constants
	epd.panelBusy.pin = EPD_BUSY_Pin;
	epd.panelBusy.port = EPD_BUSY_GPIO_Port;
	epd.panelCS.pin = EPD_CS_Pin;
	epd.panelCS.port = EPD_CS_GPIO_Port;
	epd.panelDC.pin = EPD_DC_Pin;
	epd.panelDC.port = EPD_DC_GPIO_Port;
	epd.panelReset.pin = EPD_RST_Pin;
	epd.panelReset.port = EPD_RST_GPIO_Port;

	// EPD type and PSR constants for each screen
	epd.epdType = EPD_DISPLAY_097;
	epd.displaySizeH = EPD_DISPLAY_097_SIZE_H;
	epd.displaySizeV = EPD_DISPLAY_097_SIZE_V;

	epd.epdPSR[0] = EPD_DISPLAY_097_PSR0;
	epd.epdPSR[1] = EPD_DISPLAY_097_PSR1;


	initializeGlobalUpdateCOG(&epd);
	globalUpdateDisplay(&epd, BW_0x00Buffer, BW_0x00Buffer);
	powerOffCOG(&epd);

	start_screen_update();
	write_main_temp(temp, true);
	write_low_temp(temp, true);
	write_sub_alt(alt, true);
	write_main_alt(alt, true);
	write_main_temp(temp, true);
	end_screen_update();
}

void global_update(){ //this should be changed to 'redraw' the screen from the wiped screen
	initializeGlobalUpdateCOG(&epd);
	globalUpdateDisplay(&epd, frameBuf, frameBuf);
	powerOffCOG(&epd);
}

void reset_max_min()
{
	start_screen_update();
	write_high_temp(screen_state.temperature, true);
	write_low_temp(screen_state.temperature, true);
	write_sub_alt(screen_state.altitude, true);
	end_screen_update();
}

void seal()
{
	  initializeFastUpdateCOG(&epd);
	  fastUpdateDisplay(&epd, frameBuf, HUD_v2_Im);
	  memcpy(frameBuf, HUD_v2_Im, EPD_BUF_SIZE);
	  powerOffCOG(&epd);
}



void write_main_alt(int32_t altitude, bool refresh_alt)
{
	struct write_data main_alt_write_data = {
		.font_package = MainAltitude_font,
		.char_0_h_cord = screen_state.is_imperial ? 31 : 36,
		.char_0_w_cord =5,
		.unit_is_temp = false,
		.value_to_write = altitude,
		.old_value = screen_state.altitude
	};
	write_over_value(main_alt_write_data, refresh_alt, 5);

	if (altitude > screen_state.max_altitude)
	{
		write_sub_alt(altitude, refresh_alt);
	}

	screen_state.altitude = altitude;

}

void write_main_temp(int16_t temperature, bool refresh_temp)
{
	int8_t temp_x_cord = 70;
	int8_t temp_y_cord = 120;

	struct write_data main_temp_write_data = {
		.font_package = MainTemp_font,
		.char_0_h_cord = temp_y_cord,
		.char_0_w_cord = temp_x_cord,
		.unit_is_temp = true,
		.value_to_write = temperature,
		.old_value = screen_state.temperature
	};

	write_over_value(main_temp_write_data, refresh_temp, 3);

	if (temperature < screen_state.min_temperature)
	{
		write_low_temp(temperature, refresh_temp);
	}
	if (temperature > screen_state.max_temperature)
	{
		write_high_temp(temperature, refresh_temp);
	}

	screen_state.temperature = temperature;
}

void write_high_temp(int16_t high_temp, bool refresh_high_temp)
{
	uint8_t high_x = 70; //x/y cords of 'high' top right
	uint8_t high_y = 75;
	uint8_t max_height = 25; //length of the string 'Low'
	uint8_t high_width = 12; //width of the string 'High'
	uint8_t space_between_col_and_max = 6;

	struct write_data high_temp_write_data = {
		.font_package = SubTemp_font,
		.char_0_h_cord = 35, //x/y cords of the top right of the numbers
		.char_0_w_cord = 70,
		.unit_is_temp = true,
		.value_to_write = high_temp,
		.old_value = screen_state.max_temperature
	};

	if (refresh_high_temp)
	{
		update_frame_buff(&epd, frameBuf, BW_0x00Buffer, high_x, high_y, high_width, max_height);
		update_frame_buff(&epd, frameBuf, High_SubTemp, high_x, high_y, high_width, max_height);
		update_frame_buff(&epd, frameBuf, COLON_SubTemp, high_x, high_y - space_between_col_and_max, 7, 2); //writes colon
	}

	write_over_value(high_temp_write_data, refresh_high_temp, 3);
	screen_state.max_temperature = high_temp;
}

void write_low_temp(int16_t low_temp, bool refresh_low_temp)
{
	uint8_t low_x = 84;
	uint8_t low_y = 75;
	uint8_t low_height = 19; //length of the string 'Low'
	uint8_t low_width = 8; //width of the string 'Low'
	uint8_t space_between_col_and_low = 6;

	struct write_data low_temp_write_data = {
		.font_package = SubTemp_font,
		.char_0_h_cord = 35, // x/y cords of the top right of the numbers
		.char_0_w_cord = 84,
		.unit_is_temp = true,
		.value_to_write = low_temp,
		.old_value = screen_state.min_temperature
	};

	if (refresh_low_temp)
	{
		update_frame_buff(&epd, frameBuf, BW_0x00Buffer, low_x, low_y, low_width, low_height);
		update_frame_buff(&epd, frameBuf, Low_SubTemp, low_x, low_y, low_width, low_height);
		update_frame_buff(&epd, frameBuf, COLON_SubTemp, low_x, low_y - space_between_col_and_low, 7, 2);
	}

	write_over_value(low_temp_write_data, refresh_low_temp, 3);
	screen_state.min_temperature = low_temp;
}

void start_screen_update()
{
	initializeFastUpdateCOG(&epd);

	if(epd.epdType == EPD_DISPLAY_097 ||epd.epdType == EPD_DISPLAY_154 || epd.epdType == EPD_DISPLAY_213 || epd.epdType == EPD_DISPLAY_266 || epd.epdType == EPD_DISPLAY_370 || epd.epdType == EPD_DISPLAY_437)
	{
		// Only for 1.54", 2.13", 2.66", 3.7" and 4.37" EPDs
		transmitData(&epd, 0x50, EPD_FAST_CONSTANTS + EPD_BORDER_SETTING_INDEX, 1); // Border setting
	}

	transmitData(&epd, 0x10, frameBuf, EPD_BUF_SIZE);
}

void end_screen_update()
{
	transmitData(&epd, 0x13, frameBuf, EPD_BUF_SIZE);

	if(epd.epdType == EPD_DISPLAY_097 ||epd.epdType == EPD_DISPLAY_154 || epd.epdType == EPD_DISPLAY_213 || epd.epdType == EPD_DISPLAY_266 || epd.epdType == EPD_DISPLAY_370 || epd.epdType == EPD_DISPLAY_437)
	{
		// Only for 1.54", 2.13", 2.66", 3.7" and 4.37" EPDs
		transmitData(&epd, 0x50, EPD_FAST_CONSTANTS + EPD_CDI_INDEX, 1); // CDI
	}

	updateCOG(&epd);
	powerOffCOG(&epd);
}

void write_sub_alt(int32_t sub_altitude, bool refresh_sub_alt)
{
	
	//x and y cords to place the top 'left' (screen direction) of x
	uint8_t max_x = 44;
	uint8_t max_y = 118;
	uint8_t max_height = 40; //length of the string 'Max'
	uint8_t space_between_col_and_max = 7;

	struct write_data sub_alt_write_data = {
			.font_package = SubAltitude_font,
			.char_0_h_cord = max_y - (5 * SubAltitude_font.width_px+(space_between_col_and_max*2)), 
			.char_0_w_cord = max_x,
			.unit_is_temp = false,
			.value_to_write = sub_altitude,
			.old_value = screen_state.max_altitude
		};

	//writes 'Max :' to screen
	if (refresh_sub_alt)
	{
		update_frame_buff(&epd, frameBuf, BW_0x00Buffer, max_x, max_y, sub_alt_write_data.font_package.width_px, max_height);
		//update_frame_buff(&epd, frameBuf, Max_subA, max_x, max_y, sub_alt_write_data.font_package.width_px, max_height);
		update_frame_buff(&epd, frameBuf, MountainSymbol, max_x, max_y, 14, 21);
		update_frame_buff(&epd, frameBuf, CrownSymbol, max_x+1, max_y+23, 12, 16);
		update_frame_buff(&epd, frameBuf, COLON_SubA, max_x+4, max_y - space_between_col_and_max, 10, 2);
	}

	write_over_value(sub_alt_write_data, refresh_sub_alt, 5);
	screen_state.max_altitude = sub_altitude;
}

void write_over_value(struct write_data data, bool refresh, uint8_t max_num_digits)
{
	if ((data.value_to_write < 0) != (data.old_value < 0))
	{
		refresh = true;
	}

	if (refresh)
	{
		// Clear full area
		update_frame_buff(&epd, frameBuf, BW_0x00Buffer, data.char_0_w_cord, data.char_0_h_cord, data.font_package.width_px, data.font_package.height_px * max_num_digits);
		if (data.unit_is_temp)
		{
			update_frame_buff(&epd, frameBuf, data.font_package.degree_bmp, data.char_0_w_cord - 5, data.char_0_h_cord - (data.font_package.degree_symbol_height_px), data.font_package.degree_symbol_width_px, data.font_package.degree_symbol_height_px);
		}
		else
		{
			if (screen_state.is_imperial) //(data.font_package.foot_symbol_width_px/2)
			{
				update_frame_buff(&epd, frameBuf, data.font_package.foot_bmp, data.char_0_w_cord - 5, data.char_0_h_cord - (data.font_package.foot_symbol_height_px/2), data.font_package.foot_symbol_width_px, data.font_package.foot_symbol_height_px);
			}
			else
			{
				update_frame_buff(&epd, frameBuf, data.font_package.meter_bmp, data.char_0_w_cord + data.font_package.width_px - data.font_package.meter_symbol_width_px, data.char_0_h_cord - (data.font_package.meter_symbol_height_px), data.font_package.meter_symbol_width_px, data.font_package.meter_symbol_height_px);
			}
		}
	}

	int32_t old_val = abs(data.old_value);
	int32_t new_val = abs(data.value_to_write);
	bool new_is_neg = (data.value_to_write < 0);
	bool old_is_neg = (data.old_value < 0);

	bool new_minus_placed = false;
	bool old_minus_placed = false;
	uint8_t position = 0;

	while (position < max_num_digits)
	{
		uint16_t y =  data.char_0_h_cord + (data.font_package.height_px * position);

		// Determine what is CURRENTLY in this slot on screen
		alt_slot_type_t old_type = SLOT_BLANK;
		uint8_t old_digit = 0;
		if (!refresh)
		{
			if (position == 0 || old_val > 0)
			{
				old_type = SLOT_DIGIT;
				old_digit = old_val % 10;
			}
			else if (old_is_neg && !old_minus_placed)
			{
				old_type = SLOT_MINUS;
				old_minus_placed = true;
			}
		}

		// what SHOULD be in this slot now
		alt_slot_type_t new_type = SLOT_BLANK;
		uint8_t new_digit = 0;
		if (position == 0 || new_val > 0)
		{
			new_type = SLOT_DIGIT;
			new_digit = new_val % 10;
		}
		else if (new_is_neg && !new_minus_placed)
		{
			new_type = SLOT_MINUS;
			new_minus_placed = true;
		}

		//update the display if this slot actually changed
		if (new_type != old_type || (new_type == SLOT_DIGIT && new_digit != old_digit))
		{
			// Erase old symbol if switching between digit (x=10) and minus (x=5), or clearing to blank
			if (!refresh && old_type != SLOT_BLANK && !(old_type == SLOT_DIGIT && new_type == SLOT_DIGIT))
			{
				update_frame_buff(&epd, frameBuf, BW_0x00Buffer, data.char_0_w_cord, y, data.font_package.width_px, data.font_package.height_px);
			}

			if (new_type == SLOT_DIGIT)
			{
				update_frame_buff(&epd, frameBuf, data.font_package.font_link_list[new_digit], data.char_0_w_cord, y, data.font_package.width_px, data.font_package.height_px);
			}
			else if (new_type == SLOT_MINUS)
			{
				update_frame_buff(&epd, frameBuf, data.font_package.negative_bmp, data.char_0_w_cord, y, data.font_package.width_px, data.font_package.height_px);
			}
		}

		// Stop early once both old and new representations are completely finished
		if (new_type == SLOT_BLANK && old_type == SLOT_BLANK)
		{
			break;
		}

		new_val /= 10;
		old_val /= 10;
		position++;
	}
}


/* ---- Private Functions ---- */


