# Aircon Remote (Android)

GitHub builds this into an installable Android app automatically.

After uploading these files, open the **Actions** tab, wait for the green tick,
then open **Releases** and download `AirconRemote.apk` on your phone.

If the Actions tab shows no build, the hidden `.github` folder was not uploaded.
Fix: Add file > Create new file, name it `.github/workflows/build.yml`,
paste in the contents of `build-workflow-copy.txt`, then Commit.
