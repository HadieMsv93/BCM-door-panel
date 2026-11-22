#project name
TARGET = data_logger

#directories
BUILD_DIR = ./build
INC_DIRS = . \
			./Core/Inc \
			./Drivers/HT32F493x5_FWLib_V1.2.2_184/inc \
			./Drivers/cmsis \
			./Drivers/cmsis/dsp \
			./Applications/BCM/Inc \
			./Peripherals/LIN/Inc

SRC_DIRS =	. \
			./Core/Src \
			./Startup \
			./Applications/BCM/Src \
			./Peripherals/LIN/Src \
			./Drivers/HT32F493x5_FWLib_V1.2.2_184/src

#Source files
C_SOURCES = $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))
ASM_SOURCES = $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.s))

#toolchain prefix
PREFIX = arm-none-eabi-
#compile
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE = $(PREFIX)size

#arm cortex m4
CPU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
#compiler flag
CFLAGS = $(CPU) -O0 -Wall -g -ffunction-sections -fdata-sections -DUSE_HT32F49365_64LQFP
CFLAGS += $(addprefix -I, $(INC_DIRS))

#Linker flags
LDFLAGS = $(CPU) -THT32F49365_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref
LDFLAGS += -Wl,--gc-sections

#object files
OBJS = $(addprefix $(BUILD_DIR)/, $(notdir $(C_SOURCES:.c=.o)))
OBJS += $(addprefix $(BUILD_DIR)/, $(notdir $(ASM_SOURCES:.s=.o)))

# VPATH allows make to find source files located in different source directories
VPATH = $(SRC_DIRS)

#build TARGET
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin


#create build directory
$(BUILD_DIR):
	mkdir -p $@

#create object files from compile c sources files
$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

#create object files from compile assembly sources files
$(BUILD_DIR)/%.o: %.s | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

#link object files to create executable file
$(BUILD_DIR)/$(TARGET).elf: $(OBJS) | $(BUILD_DIR)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

#convert elf file to hexadecimal file
$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf | $(BUILD_DIR)
	$(OBJCOPY) -O ihex $< $@

#convert elf file to binary file
$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf | $(BUILD_DIR)
	$(OBJCOPY) -O binary $< $@


#clear privious files
clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean

