import React, { useState } from "react";
import axios from "axios";

const RecordEditor = () => {
  const [action, setAction] = useState("insert");
  const [table, setTable] = useState("Product");
  const [formData, setFormData] = useState({});
  const [fieldName, setFieldName] = useState("");
  const [newValue, setNewValue] = useState("");
  const [fieldType, setFieldType] = useState("string");
  const [idField, setIdField] = useState("product_id");
  const [idValue, setIdValue] = useState("");

  const fieldsByTable = {
    Product: ["product_id", "product_name", "price", "stock", "category"],
    Customer: ["customer_id", "name", "email", "location", "preferred_payment"],
    TransactionRecord: ["transaction_id", "date", "customer_id", "amount", "payment_method", "status"],
    Sale: ["date", "product_id", "customer_id", "quantity", "price_per_unit", "payment_method"],
    Expense: ["date", "category", "description", "amount", "payment_method"],
  };

  const handleInputChange = (e) => {
    setFormData({ ...formData, [e.target.name]: e.target.value });
  };

  const handleSubmit = async () => {
    try {
      const payload = { table, action };

      if (action === "insert") {
        payload.data = formData;
      } else if (action === "delete") {
        payload.idField = idField;
        payload.idValue = idValue;
      } else if (action === "update") {
        payload.idField = idField;
        payload.idValue = idValue;
        payload.fieldName = fieldName;
        payload.newValue = newValue;
        payload.fieldType = fieldType;
      }

      const response = await axios.post("http://localhost:3000/api/record", payload);
      alert(response.data.message);
    } catch (error) {
      console.error(error);
      alert("Error: " + (error.response?.data?.error || error.message));
    }
  };

  return (
    <div style={{
      display: "flex",
      justifyContent: "center",
      alignItems: "flex-start",
      paddingTop: "30px",
      minHeight: "100vh",
      fontFamily: "sans-serif"
    }}>
      <form style={{ width: "100%", maxWidth: "400px" }} onSubmit={(e) => { e.preventDefault(); handleSubmit(); }}>
        <h3 style={{ textAlign: "center", marginBottom: "10px" }}>Record Editor</h3>

        <label>Action:</label>
        <select value={action} onChange={(e) => setAction(e.target.value)} style={{ width: "100%", marginBottom: "10px" }}>
          <option value="insert">Insert</option>
          <option value="delete">Delete</option>
          <option value="update">Update</option>
        </select>

        <label>Table:</label>
        <select
          value={table}
          onChange={(e) => {
            setTable(e.target.value);
            setIdField(fieldsByTable[e.target.value][0]);
          }}
          style={{ width: "100%", marginBottom: "10px" }}
        >
          {Object.keys(fieldsByTable).map((tbl) => (
            <option key={tbl} value={tbl}>{tbl}</option>
          ))}
        </select>

        {action === "insert" && fieldsByTable[table].map((field) => (
          <input
            key={field}
            type="text"
            name={field}
            placeholder={field}
            value={formData[field] || ""}
            onChange={handleInputChange}
            style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
          />
        ))}

        {action === "delete" && (
          <>
            <input
              type="text"
              placeholder="ID Field"
              value={idField}
              onChange={(e) => setIdField(e.target.value)}
              style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
            />
            <input
              type="text"
              placeholder="ID Value"
              value={idValue}
              onChange={(e) => setIdValue(e.target.value)}
              style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
            />
          </>
        )}

        {action === "update" && (
          <>
            <input
              type="text"
              placeholder="ID Field"
              value={idField}
              onChange={(e) => setIdField(e.target.value)}
              style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
            />
            <input
              type="text"
              placeholder="ID Value"
              value={idValue}
              onChange={(e) => setIdValue(e.target.value)}
              style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
            />
            <input
              type="text"
              placeholder="Field to Update"
              value={fieldName}
              onChange={(e) => setFieldName(e.target.value)}
              style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
            />
            <input
              type="text"
              placeholder="New Value"
              value={newValue}
              onChange={(e) => setNewValue(e.target.value)}
              style={{ width: "100%", marginBottom: "8px", padding: "6px" }}
            />
            <select
              value={fieldType}
              onChange={(e) => setFieldType(e.target.value)}
              style={{ width: "100%", marginBottom: "10px", padding: "6px" }}
            >
              <option value="string">String</option>
              <option value="int">Integer</option>
              <option value="double">Double</option>
            </select>
          </>
        )}

        <button type="submit" style={{ width: "100%", padding: "8px", marginTop: "10px" }}>
          Submit
        </button>
      </form>
    </div>
  );
};

export default RecordEditor;
