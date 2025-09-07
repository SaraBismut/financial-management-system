#!/bin/bash
set -e

rm -rf .git

cat > .gitignore << 'EOT'
# === Node / React ===
node_modules/
build/
dist/
npm-debug.log*
yarn-debug.log*
yarn-error.log*
package-lock.json

# === Python / ML ===
__pycache__/
*.pyc
*.pyo
*.pyd
*.log
*.sqlite3
*.db
.venv/
venv/
env/
venv_ml/
.ipynb_checkpoints/
*.egg-info/

# === C++ / CMake ===
/build/
/CMakeFiles/
/CMakeCache.txt
cmake_install.cmake
Makefile

# === IDE / System ===
.vscode/
.idea/
.DS_Store
Thumbs.db

# === Misc ===
*.bak
*.tmp
*.dll
*.exe
EOT

if [ -f "ml/venv_ml/Scripts/activate" ]; then
  source ml/venv_ml/Scripts/activate
  pip freeze > requirements.txt
  deactivate
else
  echo "⚠️ לא נמצא venv_ml - דילוג על יצירת requirements.txt"
fi

git init
git add .
git commit -m "Initial commit - clean project with requirements.txt"

git remote add origin https://github.com/SaraBismut/financial-management-system.git
git branch -M main

git push -u --force origin main
