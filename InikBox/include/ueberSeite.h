#pragma once

#include <Arduino.h>

inline String ueberSeiteStyle() {
  return String(R"RAW(<style>
    body {
      font-family: system-ui, -apple-system, "Segoe UI", Roboto, Arial, sans-serif;
      max-width: 640px;
      margin: 0 auto;
      padding: 1rem;
      background: #eef2f6;
      color: #1f2933;
      line-height: 1.55;
    }
    header {
      background: #0b3d91;
      color: #ffffff;
      padding: 1rem 1.25rem;
      border-radius: 10px;
      margin-bottom: 1rem;
    }
    img {
      display: block;
      margin: 0 auto;
    }
    header h1 {
      margin: 0;
      font-size: 1.4rem;
    }
    section {
      background: #ffffff;
      padding: 1rem 1.25rem;
      border-radius: 10px;
      margin-bottom: 1rem;
      box-shadow: 0 1px 3px rgba(0, 0, 0, 0.12);
    }
    h2 {
      margin-top: 0;
      margin-bottom: 0.5rem;
      color: #0b3d91;
      font-size: 1.1rem;
    }
    ul {
      margin: 0.25rem 0 0;
      padding-left: 1.25rem;
    }
    li {
      margin-bottom: 0.35rem;
    }
    .zurueck {
      text-align: center;
    }
    .zurueck a {
      display: inline-block;
      background: #0b3d91;
      color: #ffffff;
      text-decoration: none;
      padding: 0.6rem 1.2rem;
      border-radius: 6px;
    }
    .zurueck a:hover {
      background: #0a3375;
</style>)RAW");
}
