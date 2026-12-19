aws ec2 create-key-pair --key-name dev-ec2-key --query 'KeyMaterial' --output text > dev-ec2-key.pem
chmod 0600 dev-ec2-key.pem

cd cdk-env
cdk deploy --outputs-file outputs.json
