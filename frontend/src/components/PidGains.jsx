import { useState } from "react";

const DEFAULT_GAINS = { kp: 25.0, ki: 0.0, kd: 0.8 };

export default function PidGains({ gains, onChange }) {
  const handleChange = (key, value) => {
    const num = parseFloat(value);
    if (isNaN(num)) return;

    const next = { ...gains, [key]: num };
    onChange(next);

    fetch("/pid", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(next),
    }).catch(() => {});
  };

  const handleReset = () => {
    onChange(DEFAULT_GAINS);

    fetch("/pid", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(DEFAULT_GAINS),
    }).catch(() => {});
  };

  const rows = [
    { key: "kp", label: "Kp", min: 0, max: 100, step: 0.1 },
    { key: "ki", label: "Ki", min: 0, max: 100, step: 0.01 },
    { key: "kd", label: "Kd", min: 0, max: 50, step: 0.01 },
  ];

  return (
    <div className="pid-gains">
      <div className="pid-header">
        <h3>PID Gains</h3>
        <button className="pid-reset" onClick={handleReset}>
          Reset
        </button>
      </div>

      {rows.map(({ key, label, min, max, step }) => (
        <div key={key} className="pid-row">
          <label className="pid-label">{label}</label>
          <input
            type="range"
            className="pid-slider"
            min={min}
            max={max}
            step={step}
            value={gains[key]}
            onChange={(e) => handleChange(key, e.target.value)}
          />
          <input
            type="number"
            className="pid-input"
            min={min}
            max={max}
            step={step}
            value={gains[key]}
            onChange={(e) => handleChange(key, e.target.value)}
          />
        </div>
      ))}
    </div>
  );
}
