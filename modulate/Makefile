CC = gcc
CFLAGS = -Wall -Wextra -O3 -g
LDFLAGS = -lsndfile -lfftw3 -lm

# Source files
SRCS = main.c wav_io.c mod_cw.c mod_am.c mod_ssb.c mod_dsb.c mod_nfm.c mod_wfms.c utils.c
OBJS = $(SRCS:.c=.o)
DEPS = $(SRCS:.c=.d)

TARGET = modulate

.PHONY: all clean tests clean_tests

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Automatic dependency generation
%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

TEST_DIR = tests
WAV_FILES = $(wildcard $(TEST_DIR)/*.wav)
MODULATIONS = cw am lsb usb dsb nfm wfms

tests: $(TARGET)
	@mkdir -p $(TEST_DIR)
	@for wav in $(WAV_FILES); do \
		for mod in $(MODULATIONS); do \
			if [ "$$mod" = "cw" ]; then \
				./$(TARGET) --modulation=cw --out=$(TEST_DIR)/cw.iq; \
			else \
				out_name=$${wav%.wav}_$${mod}.iq; \
				echo "Testing $$wav with $$mod modulation..."; \
				./$(TARGET) --modulation=$$mod --out=$$out_name $$wav; \
			fi; \
		done; \
	done

clean_tests:
	rm -f $(TEST_DIR)/*.iq
