# Security Policy

## Supported Versions

| Version | Supported |
| :--- | :--- |
| `2.0.x` | Yes |
| `< 2.0.0` | No (legacy v1 prototype) |

## Reporting a Vulnerability

Please report security issues privately rather than opening a public GitHub issue:

- **GitHub Security Advisories:** Use the private "Report a vulnerability" button on the repository Security tab.
- **Email:** `security@aventinelabs.com`

Include reproduction steps, the `.jmx` input or flags triggering the issue, OS/compiler version, and any sanitizer (`ASan`/`UBSan`) stack traces. We acknowledge reports within 48 hours and publish coordinated advisories with regression tests once patched.

## Security Design Notes

- Testudo-JMX enforces bounded template recursion (second-order `${...}` injection defense verified by mutant `M-TBIN-04`), bounded loop/duration admission (`M-TBIN-01`), and zero dynamic code evaluation (`eval`/`Groovy`/`BeanShell` scripts are never executed).
- All CI verification suites run under `AddressSanitizer` and `UndefinedBehaviorSanitizer` (`-fsanitize=address,undefined`).
