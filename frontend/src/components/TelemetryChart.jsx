import {
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  Legend,
  ResponsiveContainer,
} from "recharts";

const formatTime = (ts) => {
  if (!ts) return "";
  const d = new Date(ts);
  return d.toLocaleTimeString();
};

export default function TelemetryChart({ data, fields, colors }) {
  if (fields.length === 0) {
    return (
      <div className="chart-empty">
        Select at least one field to display
      </div>
    );
  }

  return (
    <ResponsiveContainer width="100%" height="100%">
      <LineChart data={data} margin={{ top: 10, right: 20, bottom: 10, left: 10 }}>
        <CartesianGrid strokeDasharray="3 3" stroke="#333" />

        <XAxis
          dataKey="timestamp"
          tickFormatter={formatTime}
          stroke="#888"
          tick={{ fontSize: 12 }}
        />

        <YAxis
          stroke="#888"
          tick={{ fontSize: 12 }}
          width={60}
        />

        <Tooltip
          labelFormatter={formatTime}
          contentStyle={{
            backgroundColor: "#1a1a2e",
            border: "1px solid #444",
            borderRadius: "6px",
          }}
          labelStyle={{ color: "#ccc" }}
        />

        <Legend />

        {fields.map((field) => (
          <Line
            key={field}
            type="monotone"
            dataKey={field}
            stroke={colors[field]}
            dot={false}
            strokeWidth={2}
            isAnimationActive={false}
          />
        ))}
      </LineChart>
    </ResponsiveContainer>
  );
}
