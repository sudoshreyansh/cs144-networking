aws ec2 delete-key-pair --key-name dev-ec2-key
rm dev-ec2-key.pem

cd cdk-env
cdk destroy
