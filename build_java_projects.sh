cd ./floodlight-0.90 && ant clean && ant
cp ./target/floodlight.jar ../controller/lib/floodlight.jar

cd ../controller && ant clean && ant
cd ../apps/ && ant clean && ant

