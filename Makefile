CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread

FUENTES = rw.cpp comun.cpp monitor_rw.cpp monitor_lectores.cpp monitor_escritores.cpp \
          monitor_fifo.cpp control_atomico_rw.cpp verificador.cpp
CABECERAS = $(wildcard *.h)

rw: $(FUENTES) $(CABECERAS)
	$(CXX) $(CXXFLAGS) $(FUENTES) -o rw

# Versión con ThreadSanitizer
rw_tsan: $(FUENTES) $(CABECERAS)
	$(CXX) $(CXXFLAGS) -g -fsanitize=thread $(FUENTES) -o rw_tsan

tsan: rw_tsan

clean:
	rm -f rw rw_tsan

.PHONY: tsan clean
