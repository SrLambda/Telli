FROM python:3.12-slim
WORKDIR /app
RUN pip install --no-cache-dir fastapi==0.115.12 uvicorn==0.34.2 paho-mqtt==2.1.0
COPY main.py panel.html ./
CMD ["uvicorn","main:app","--host","0.0.0.0","--port","8080"]
