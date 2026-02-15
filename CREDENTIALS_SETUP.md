# Credential Management Setup

This file was created automatically to help you manage credentials securely.

## ✅ What Has Been Set Up

1. **`.gitignore`** - Updated to exclude sensitive files
2. **`include/credentials.h.template`** - Template for your credentials
3. **`src/main.cpp`** - Updated to use credentials from header file

## 🔐 How to Set Up Your Credentials

### Step 1: Create Your Credentials File

```bash
cp include/credentials.h.template include/credentials.h
```

### Step 2: Edit Your Credentials

Open `include/credentials.h` and update with your actual values:

```cpp
#define DEFAULT_WIFI_SSID "Amber12"
#define DEFAULT_WIFI_PASSWORD "your_actual_password"
#define WIZ_PLUG_DEFAULT_IP "192.168.1.72"
```

### Step 3: Verify .gitignore

The `include/credentials.h` file is already in `.gitignore` and will NOT be committed to git.

## 📁 Files Protected by .gitignore

The following files will never be committed:

- `include/credentials.h` - Your actual credentials
- `src/credentials.h` - Alternative location
- `credentials.h` - Any location
- `config.h` - Configuration files
- `secrets.h` - Secret files
- `*.pem`, `*.key`, `*.crt` - Certificate files

## 🚀 Workflow

### First Time Setup (New Developer)
```bash
# Clone the repository
git clone <repo-url>
cd esp32_thermostat

# Create credentials file from template
cp include/credentials.h.template include/credentials.h

# Edit with your credentials
nano include/credentials.h  # or use your preferred editor

# Build and upload
pio run --target upload
```

### Daily Development
```bash
# Make code changes (credentials.h is ignored)
git add .
git commit -m "Your changes"
git push

# Your credentials.h stays local and won't be pushed
```

### Sharing with Team
- Only share the template file: `include/credentials.h.template`
- Never share `include/credentials.h`
- Each team member creates their own credentials.h

## ⚠️ Important Notes

### What Gets Committed to Git
✅ `include/credentials.h.template` - Template with placeholder values
✅ `src/main.cpp` - Code that reads from credentials.h
✅ `.gitignore` - Rules to exclude credentials

### What Stays Local (Never Committed)
❌ `include/credentials.h` - Your actual credentials
❌ Any `*.key`, `*.pem`, `*.crt` files
❌ Local configuration files

## 🔍 Verify Before Pushing

Always check what's being committed:

```bash
# See what will be committed
git status

# See the actual diff
git diff

# Check if credentials.h is ignored
git check-ignore include/credentials.h
# Should output: include/credentials.h (meaning it's ignored)
```

## 🛠️ If You Accidentally Committed Credentials

If you already committed credentials to git:

```bash
# Remove from git but keep local file
git rm --cached include/credentials.h

# Commit the removal
git commit -m "Remove credentials from git"

# Push the change
git push

# If already pushed to remote, consider rotating credentials!
```

## 📚 Best Practices

1. **Never hardcode credentials** in source files
2. **Use the template** for sharing configuration structure
3. **Rotate credentials** if they're accidentally exposed
4. **Check before committing** - Use `git status` and `git diff`
5. **Use environment variables** for CI/CD pipelines

## 🔄 Alternative: Environment Variables (Advanced)

For CI/CD or multiple environments, you can use:

```cpp
#ifndef DEFAULT_WIFI_SSID
  #define DEFAULT_WIFI_SSID "Amber12"
#endif
```

Then pass via build flags in `platformio.ini`:
```ini
build_flags = 
    -DDEFAULT_WIFI_SSID=\"MyWiFi\"
    -DDEFAULT_WIFI_PASSWORD=\"MyPass\"
```

## 📞 Need Help?

- Check `.gitignore` to see what's excluded
- Use `git check-ignore <filename>` to verify
- Review the template in `include/credentials.h.template`

---

**Remember: Security is everyone's responsibility! 🔒**
