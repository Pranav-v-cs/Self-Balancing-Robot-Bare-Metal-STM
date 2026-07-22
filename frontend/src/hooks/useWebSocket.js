import { useState, useEffect, useRef, useCallback } from "react";

const MAX_POINTS = 500;
const WS_URL = `ws://${window.location.host}/ws`;
const HISTORY_URL = `/telemetry/history?limit=${MAX_POINTS}`;

function generateMockSample(t, gains) {
  const noise = () => Math.random() * 0.5 - 0.25;
  const accel = 20 * Math.sin(t * 0.5) + noise();
  const gyro = 10 * Math.cos(t * 0.5) + noise();
  const kalman = 0.7 * accel + 0.3 * gyro + noise();
  const error = 0 - kalman;
  const pid = gains.kp * error + gains.ki * error * 0.1 + gains.kd * (-gyro * 0.5);
  const pwm = Math.max(0, Math.min(1000, 500 + pid));

  return {
    ACCEL_ANGLE: +accel.toFixed(2),
    GYRO_ANGLE: +gyro.toFixed(2),
    KALMAN_ANGLE: +kalman.toFixed(2),
    PID_OUT: +pid.toFixed(2),
    PWM_OUT: Math.round(pwm),
    timestamp: new Date().toISOString(),
  };
}

export default function useWebSocket(mock = false, gains = { kp: 25, ki: 0, kd: 0.8 }) {
  const [data, setData] = useState([]);
  const [connected, setConnected] = useState(false);
  const wsRef = useRef(null);
  const reconnectTimer = useRef(null);
  const mockTimer = useRef(null);
  const mockTime = useRef(0);

  const stopMock = useCallback(() => {
    if (mockTimer.current) {
      clearInterval(mockTimer.current);
      mockTimer.current = null;
    }
  }, []);

  const startMock = useCallback(() => {
    stopMock();
    mockTime.current = 0;
    setData([]);

    mockTimer.current = setInterval(() => {
      mockTime.current += 0.1;
      const sample = generateMockSample(mockTime.current, gains);

      setData((prev) => {
        const next = [...prev, sample];
        return next.length > MAX_POINTS ? next.slice(-MAX_POINTS) : next;
      });
    }, 100);
  }, [stopMock, gains]);

  const connect = useCallback(() => {
    if (wsRef.current?.readyState === WebSocket.OPEN) return;

    const ws = new WebSocket(WS_URL);
    wsRef.current = ws;

    ws.onopen = () => {
      setConnected(true);

      fetch(HISTORY_URL)
        .then((res) => res.json())
        .then((history) => {
          setData(history.slice(-MAX_POINTS));
        })
        .catch(() => {});
    };

    ws.onmessage = (event) => {
      const sample = JSON.parse(event.data);

      setData((prev) => {
        const next = [...prev, sample];
        return next.length > MAX_POINTS ? next.slice(-MAX_POINTS) : next;
      });
    };

    ws.onclose = () => {
      setConnected(false);
      reconnectTimer.current = setTimeout(connect, 2000);
    };

    ws.onerror = () => {
      ws.close();
    };
  }, []);

  useEffect(() => {
    if (mock) {
      startMock();
      return () => stopMock();
    }

    stopMock();
    setData([]);
    connect();

    return () => {
      clearTimeout(reconnectTimer.current);
      wsRef.current?.close();
    };
  }, [mock, connect, startMock, stopMock]);

  return { data, connected: mock ? false : connected };
}
