import { useState, useCallback } from "react";
import useWebSocket from "../hooks/useWebSocket";
import TelemetryChart from "./TelemetryChart";
import FieldSelector from "./FieldSelector";
import PidGains from "./PidGains";

const DEFAULT_GAINS = { kp: 25.0, ki: 0.0, kd: 0.8 };

const ALL_FIELDS = [
  "ACCEL_ANGLE",
  "GYRO_ANGLE",
  "KALMAN_ANGLE",
  "PID_OUT",
  "PWM_OUT",
];

const FIELD_COLORS = {
  ACCEL_ANGLE: "#8884d8",
  GYRO_ANGLE: "#82ca9d",
  KALMAN_ANGLE: "#ff7300",
  PID_OUT: "#d32f2f",
  PWM_OUT: "#0288d1",
};

export default function Dashboard() {
  const [mock, setMock] = useState(true);
  const [pidGains, setPidGains] = useState(DEFAULT_GAINS);
  const { data, connected } = useWebSocket(mock, pidGains);
  const [activeFields, setActiveFields] = useState(
    new Set(ALL_FIELDS.slice(0, 3))
  );

  const toggleField = (field) => {
    setActiveFields((prev) => {
      const next = new Set(prev);
      if (next.has(field)) {
        next.delete(field);
      } else {
        next.add(field);
      }
      return next;
    });
  };

  return (
    <div className="dashboard">
      <header className="dashboard-header">
        <h1>Telemetry Dashboard</h1>

        <div className="header-controls">
          <label className="mock-toggle">
            <span className="mock-label">Mock</span>
            <input
              type="checkbox"
              checked={mock}
              onChange={(e) => setMock(e.target.checked)}
            />
            <span className="mock-track" />
          </label>

          <span className={`status ${connected ? "connected" : "disconnected"}`}>
            {connected ? "● Live" : mock ? "● Mock" : "● Disconnected"}
          </span>
        </div>
      </header>

      <div className="dashboard-body">
        <aside className="sidebar">
          <PidGains gains={pidGains} onChange={setPidGains} />

          <FieldSelector
            fields={ALL_FIELDS}
            active={activeFields}
            colors={FIELD_COLORS}
            onToggle={toggleField}
          />
        </aside>

        <main className="chart-area">
          <TelemetryChart
            data={data}
            fields={[...activeFields]}
            colors={FIELD_COLORS}
          />
        </main>
      </div>
    </div>
  );
}
