ARTIFACT = qnx_surgguard

#Build architecture/variant string, possible values: x86, armv7le, etc...
PLATFORM ?= aarch64le

#Build profile, possible values: release, debug, profile, coverage
BUILD_PROFILE ?= debug

CONFIG_NAME ?= $(PLATFORM)-$(BUILD_PROFILE)
OUTPUT_DIR = build/$(CONFIG_NAME)
TARGET = $(OUTPUT_DIR)/$(ARTIFACT)

#Compiler definitions

CC = qcc -Vgcc_nto$(PLATFORM)
CXX = q++ -Vgcc_nto$(PLATFORM)_cxx
LD = $(CC)

#User defined include/preprocessor flags and libraries

#INCLUDES += -I/path/to/my/lib/include
#INCLUDES += -I../mylib/public

#LIBS += -L/path/to/my/lib/$(PLATFORM)/usr/lib -lmylib
#LIBS += -L../mylib/$(OUTPUT_DIR) -lmylib

LIBS += -lm

#Compiler flags for build profiles
CCFLAGS_release += -O2
CCFLAGS_debug += -g -O0 -fno-builtin
CCFLAGS_coverage += -g -O0 -ftest-coverage -fprofile-arcs
LDFLAGS_coverage += -ftest-coverage -fprofile-arcs
CCFLAGS_profile += -g -O0 -finstrument-functions
LIBS_profile += -lprofilingS

#Generic compiler flags (which include build type flags)
CCFLAGS_all += -Wall -fmessage-length=0
CCFLAGS_all += $(CCFLAGS_$(BUILD_PROFILE))
#Shared library has to be compiled with -fPIC
#CCFLAGS_all += -fPIC
LDFLAGS_all += $(LDFLAGS_$(BUILD_PROFILE))
LIBS_all += $(LIBS_$(BUILD_PROFILE))
DEPS = -Wp,-MMD,$(@:%.o=%.d),-MT,$@

#Macro to expand files recursively: parameters $1 - directory, $2 - extension, i.e. cpp
rwildcard = $(wildcard $(addprefix $1/*.,$2)) $(foreach d,$(wildcard $1/*),$(call rwildcard,$d,$2))

#Source files for each program
SRCS_SUPERVISOR = src/safety_supervisor.c
SRCS_ADVISOR = src/ai_advisor.c
SRCS_ARM_SIM = src/arm_sim.c

#Object files
OBJS_SUPERVISOR = $(OUTPUT_DIR)/safety_supervisor.o
OBJS_ADVISOR = $(OUTPUT_DIR)/ai_advisor.o
OBJS_ARM_SIM = $(OUTPUT_DIR)/arm_sim.o

#Targets
TARGET_SUPERVISOR = $(OUTPUT_DIR)/safety_supervisor
TARGET_ADVISOR = $(OUTPUT_DIR)/ai_advisor
TARGET_ARM_SIM = $(OUTPUT_DIR)/arm_sim

#Compiling rule for supervisor
$(OUTPUT_DIR)/safety_supervisor.o: src/safety_supervisor.c
	@mkdir -p $(dir $@)
	$(CC) -c $(DEPS) -o $@ $(INCLUDES) $(CCFLAGS_all) $(CCFLAGS) $<

#Compiling rule for advisor
$(OUTPUT_DIR)/ai_advisor.o: src/ai_advisor.c
	@mkdir -p $(dir $@)
	$(CC) -c $(DEPS) -o $@ $(INCLUDES) $(CCFLAGS_all) $(CCFLAGS) $<

#Compiling rule for arm_sim
$(OUTPUT_DIR)/arm_sim.o: src/arm_sim.c
	@mkdir -p $(dir $@)
	$(CC) -c $(DEPS) -o $@ $(INCLUDES) $(CCFLAGS_all) $(CCFLAGS) $<

#Linking rules
$(TARGET_SUPERVISOR): $(OBJS_SUPERVISOR)
	$(LD) -o $(TARGET_SUPERVISOR) $(LDFLAGS_all) $(LDFLAGS) $(OBJS_SUPERVISOR) $(LIBS_all) $(LIBS)

$(TARGET_ADVISOR): $(OBJS_ADVISOR)
	$(LD) -o $(TARGET_ADVISOR) $(LDFLAGS_all) $(LDFLAGS) $(OBJS_ADVISOR) $(LIBS_all) $(LIBS)

$(TARGET_ARM_SIM): $(OBJS_ARM_SIM)
	$(LD) -o $(TARGET_ARM_SIM) $(LDFLAGS_all) $(LDFLAGS) $(OBJS_ARM_SIM) $(LIBS_all) $(LIBS)

#Rules section for default compilation and linking
all: $(TARGET_SUPERVISOR) $(TARGET_ADVISOR) $(TARGET_ARM_SIM)

clean:
	rm -fr $(OUTPUT_DIR)

rebuild: clean all

#Inclusion of dependencies
-include $(OBJS_SUPERVISOR:%.o=%.d) $(OBJS_ADVISOR:%.o=%.d) $(OBJS_ARM_SIM:%.o=%.d)