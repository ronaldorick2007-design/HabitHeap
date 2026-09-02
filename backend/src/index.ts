import express from "express";
import cors from "cors";

const app = express();
const PORT = process.env.PORT || 4000;

app.use(cors());
app.use(express.json());

let fruits = ["Apple", "Banana", "Mango", "Pineapple", "Strawberry"];

app.get("/api/health", (req, res) => {
  res.json({ status: "ok", message: "Habit Tracker API is alive 👋" });
});

app.get("/api/fruits", (req, res) => {
  res.json({ fruits });
});

app.post("/api/fruits", (req, res) => {
  const { name } = req.body;
  if (!name || typeof name !== "string" || !name.trim()) {
    return res.status(400).json({ error: "name is required" });
  }
  fruits.push(name.trim());
  res.status(201).json({ fruits });
});

app.listen(PORT, () => {
  console.log(`Server running on http://localhost:${PORT}`);
});