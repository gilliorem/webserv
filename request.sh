#! /bin/sh
#printf "POST /uploads/zootycoon.webp HTTP/1.1\r\nAccept: image/webp, */*\r\nContent-Type: multipart/form-data; boundary=---------------------------219493771727403213993181042749\r\nContent-Length: 45924\r\n\r\nzootycoon.webp\n"
curl -F "image=@/zootycoon.webp" localhost:8080/uploads
