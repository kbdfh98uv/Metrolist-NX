.PHONY: all switch1 switch2 test-ui clean

all: switch1 switch2

switch1:
	$(MAKE) -C switch1

switch2:
	$(MAKE) -C switch2

test-ui:
	$(MAKE) -C common/tests run

clean:
	$(MAKE) -C switch1 clean
	$(MAKE) -C switch2 clean
