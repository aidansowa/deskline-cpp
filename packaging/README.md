# Registry packaging templates

These files prepare vcpkg and Conan Center submissions. They are not
published packages, and no pull request has been submitted from this
folder.

Before submission:

1. Create the public source repository `aidansowa/deskline-cpp`.
2. Copy the SDK root files into that repository.
3. Tag the exact release as `v0.1.0`.
4. Download the GitHub tag archive.
5. Replace the pending vcpkg SHA512 and Conan SHA256 placeholders
   with hashes of that exact archive.
6. Recheck dependency versions in vcpkg and Conan Center.
7. Test the vcpkg overlay port and Conan recipe locally.
8. Submit each registry pull request only after those checks pass.

The placeholders are deliberate. A hash cannot be correct before the
public tag archive exists.
