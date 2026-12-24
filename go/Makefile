GO = go
TARGET = laba2

all: $(TARGET)

$(TARGET): *.go go.mod
	$(GO) build -o $(TARGET) .

clean:
	rm -f $(TARGET)

.PHONY: all clean
