WORKS = hw1 lab1 lab2 lab3

all test sanitize clean:
	@for work in $(WORKS); do \
		echo "== $$work"; \
		$(MAKE) --no-print-directory -C $$work $@ || exit 1; \
	done

.PHONY: all test sanitize clean
