
set terminal wxt size 1280,720 enhanced font "Arial,12" title "Взаимная функция неопределенности"
set mouse 

show terminal

set title "Взаимная функция неопределенности" font "Arial,16"
set xlabel "Частота" font "Arial,12"
set ylabel "Сдвиг по времени" font "Arial,12" 
set zlabel "Корреляция" font "Arial,12"

set grid
set grid xtics ytics ztics lc rgb "#dddddd"
set key outside top right

set view 60, 30

set hidden3d

set palette rgbformulae 33,13,10 
set colorbox vertical user origin 0.92,0.2 size 0.03,0.6

set ticslevel 0  # чтобы ось Z начиналась с нуля
set xyplane at 0  # плоскость XY на уровне z=0

splot 'data/data.txt' using 1:2:3 with pm3d title "Корреляция" 
