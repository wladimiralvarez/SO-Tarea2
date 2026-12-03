# SO-Tarea2
Para crear el ejecutable compilar con: make  
La ejecución debe tener la siguiente estrucutra:
./rw <cond|atomic> <lectores|escritores|fifo> <L> <E> <K> <dur_lec_us> <dur_esc_us> [notraza]  
luego un ejemplo de ejecución es: ./rw atomic escritores 8 8 100 0 0  
y otro ej. es: ./rw cond fifo 8 1 200 1000 100  
