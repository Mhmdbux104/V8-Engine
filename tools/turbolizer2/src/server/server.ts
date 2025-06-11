import { createServer } from 'http'
import * as express from 'express';
import * as path from 'path';

const port = 3000

const app = express();
app.use(express.static(path.join(__dirname, '../client')))

const server = createServer(app)

server.listen(port, () => {
  console.log('Server listening on port ' + port)
})