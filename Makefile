SAFECC ?= safecc
FLAGS = -std=c23 -O2 -Wall -Wextra -Werror -Wconversion -Wformat=2
.PHONY: all serve test clean
all: build/render
	mkdir -p build/site
	cp -R static/. build/site/
	cd build/site && for root in . compare; do \
		mkdir -p $$root/buttercup $$root/grove $$root/fridge $$root/dial $$root/picnic && \
		ln -sfn grove $$root/night && ln -sfn picnic $$root/hotline; done
	cd build/site && ../render > ../labels.html
	# Keep bookmarked root recipes working. Open D at home and A in the comparison.
	cd build/site && cp dial/*.html . && cp compare/buttercup/*.html compare/
	sed '/<!-- labels -->/r build/labels.html' src/guide.html > build/site/guide/index.html
serve: all
	python3 -m http.server 7357 --bind 127.0.0.1 --directory build/site
test: all
	node tests/journey.cjs
build/render: src/render.c src/menu.h src/method.h
	mkdir -p build
	$(SAFECC) $(FLAGS) $< -o $@
clean:
	rm -rf build
