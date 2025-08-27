CXX        := g++
EMCXX      := em++
CXXFLAGS   := -std=c++17 -Wall -Wextra -pedantic -O3 -DNDEBUG
EMFLAGS    := -sINCOMING_MODULE_JS_API="" -sWASM=1 -sSTANDALONE_WASM=1 --no-entry
SRC        := main.cpp
EMSRC      := wasm_binding.cpp
JSXDIR     := jsx
JSXSRC     := main.jsx
JSDIR      := js
JS         := $(JSXSRC:%.jsx=%.js)
EXECUTABLE := tide
WASM       := tide.wasm

all: $(EXECUTABLE) index.html

$(JSDIR):
	mkdir -p $@

$(JSDIR)/%.js: $(JSXDIR)/%.jsx | $(JSDIR)
	npx babel --plugins @babel/plugin-transform-react-jsx $< -o $@

index.html: index_template.html $(WASM) $(foreach js, $(JS), $(JSDIR)/$(js))
	base64 -i $(WASM) | tr -d '\n' > tide.wasm.b64
	cp index_template.html index.html
	sed -f substitutions.sed index_template.html > index.html.tmp
	sed -f newline_fix.sed index.html.tmp > $@
	rm tide.wasm.b64
	rm index.html.tmp

$(EXECUTABLE): $(SRC)
	$(CXX) $(CXXFLAGS) $< -o $@
	
$(WASM): $(EMSRC)
	$(EMCXX) $(CXXFLAGS) $(EMFLAGS) $< -o $@

clean:
	rm -rf $(EXECUTABLE) $(WASM) index.html $(JSDIR)

.PHONY: all clean
