export default function FieldSelector({ fields, active, colors, onToggle }) {
  return (
    <div className="field-selector">
      <h3>Fields</h3>

      {fields.map((field) => (
        <label key={field} className="field-option">
          <input
            type="checkbox"
            checked={active.has(field)}
            onChange={() => onToggle(field)}
          />
          <span
            className="field-swatch"
            style={{ backgroundColor: colors[field] }}
          />
          <span className="field-label">{field}</span>
        </label>
      ))}
    </div>
  );
}
