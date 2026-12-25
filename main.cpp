#include <vector>
#include <iterator>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <tuple>

class GoodMap{
	private:
		std::vector<int> BucketLens;
		std::vector<std::vector<std::vector<uint16_t>>> keys;
		std::vector<std::vector<std::vector<uint16_t>>> values;
	public:
		void add(std::vector<uint16_t>&& key, std::vector<uint16_t>&& value){
			int TargetLen = key.size();
			if(TargetLen == 0){
				return;
			}
			
			auto it = std::lower_bound(BucketLens.begin(), BucketLens.end(), TargetLen);
			int index = std::distance(BucketLens.begin(), it);

			if(it == BucketLens.end() || *it != TargetLen){
				if(BucketLens.empty()){
					BucketLens.push_back(TargetLen);
				}
				else{
					index = 0;
					while(index < BucketLens.size() && TargetLen > BucketLens[index]){
						index++;
					}
					BucketLens.insert(BucketLens.begin() + index, TargetLen);
				}
				keys.insert(keys.begin() + index, std::vector<std::vector<uint16_t>>());
				values.insert(values.begin() + index, std::vector<std::vector<uint16_t>>());
			}

			auto it_key = std::find(keys[index].begin(), keys[index].end(), key);

			if(it_key != keys[index].end()){
				return;
			}

			keys[index].push_back(std::move(key));
			values[index].push_back(std::move(value));
		}

		void remove(std::vector<uint16_t>& key){
			int TargetLen = key.size();
			if(TargetLen == 0){
				return;
			}
			
			auto it_bucket = std::lower_bound(BucketLens.begin(), BucketLens.end(), TargetLen);
			if(it_bucket == BucketLens.end() || *it_bucket != TargetLen){
				return;
			}
			int index = std::distance(BucketLens.begin(), it_bucket);

			auto& InsideKeys = keys[index];
			auto& InsideValues = values[index];

			auto it_keys = std::find(InsideKeys.begin(), InsideKeys.end(), key);
			if(it_keys == keys[index].end()){
				return;
			}
			int index2 = std::distance(InsideKeys.begin(), it_keys);
			
			InsideKeys.erase(InsideKeys.begin() + index2);
			InsideValues.erase(InsideValues.begin() + index2);

		}

		std::vector<uint16_t> get(const std::vector<uint16_t>& key){
			int TargetLen = key.size();
			if(TargetLen == 0){
				return std::vector<uint16_t>();
			}
			
			auto it_bucket = std::lower_bound(BucketLens.begin(), BucketLens.end(), TargetLen);
			if(it_bucket == BucketLens.end() || *it_bucket != TargetLen){
				return std::vector<uint16_t>();
			}
			int index = std::distance(BucketLens.begin(), (std::vector<int>::iterator)it_bucket);
			
			auto& InsideKeys = keys[index];
			auto& InsideValues = values[index];

			auto it_keys = std::find(InsideKeys.begin(), InsideKeys.end(), key);
			if(it_keys == keys[index].end()){
				return std::vector<uint16_t>();
			}
			int index2 = std::distance(InsideKeys.begin(), it_keys);

			return InsideValues[index2];
		}

};

std::tuple<GoodMap*, std::vector<std::string>, std::vector<std::vector<float>>> parse(){	
	std::ifstream configs_file("config.txt");
	// 0 knowledge file, 1 knowledge buckets, 2 embedding lens
	int configs_i = 0;
	// bucket size & how many
	std::vector<int> knowledge_buckets;
	std::ifstream knowledge_file;
	std::string line;
	int EmbeddingsLens;
	std::stringstream line_stream;
	while(std::getline(configs_file, line)){
		if(line.at(0) == '#' || line.empty()){
			continue;
		}
		switch(configs_i){
			case 0:
				knowledge_file.open(line, std::ios::binary);
				break;
			case 1:
				line_stream.str(line);
				uint16_t temp;
				while(line_stream >> temp){
					knowledge_buckets.push_back(temp);
				}
				break;
			case 2:
				line_stream.clear();
				line_stream.str(line);
				line_stream >> EmbeddingsLens;
				std::cout << line_stream.str();
				break;
		}
		configs_i++;
	}
	configs_file.close();

	if(knowledge_buckets.size() < 2){
		return {nullptr, {}, {}};
	}
	GoodMap* patterns = new GoodMap();
	int knowledge_buckets_i = 0;
	std::vector<std::vector<uint16_t>> knowledge_keys;
	std::vector<std::vector<uint16_t>> knowledge_values;
	std::vector<uint16_t> knowledge_buf;
	while(knowledge_buckets_i < knowledge_buckets.size()){
		for(int i = 0; i < knowledge_buckets[knowledge_buckets_i+1]; i++){
			int read_i = 0;
			uint16_t temp;
			std::vector<uint16_t> knowledge_keys_temp;
			std::vector<uint16_t> knowledge_values_temp;
			while(read_i < knowledge_buckets[knowledge_buckets_i] && knowledge_file.read((char*)(&temp), 2)){
				knowledge_keys_temp.push_back(temp);
				std::cout << "k: " << temp << "\n";
				read_i++;
			}
			while(knowledge_file.read((char*)(&temp), 2)){
				if(temp == 0){ break; }
				std::cout << "v: " << temp << "\n";
				knowledge_values_temp.push_back(temp);
			}
			patterns->add(std::move(knowledge_keys_temp), std::move(knowledge_values_temp));
		}
		knowledge_buckets_i += 2;
	}

	char temp;
	std::string buf;
	std::vector<std::vector<float>> embeddings;
	std::vector<std::string> tokens;
	while(knowledge_file.get(temp)){
	std::cout << std::hex << (unsigned int)temp << std::dec << " " << temp << "\n";
		if(temp != 0x00){
			buf.push_back(temp);
		}
		else{
			std::cout << "here\n";
			std::cout << "buf: " << buf << "\n";
			tokens.push_back(buf);
			buf.clear();
			float temp;
			std::vector<float> temp_emb;
			std::cout << "emb lens: " << EmbeddingsLens << "\n";
			for(int i = 0; i < EmbeddingsLens; i++){
				knowledge_file.read((char*)(&temp), sizeof(temp));
				std::cout << "emb: " << temp << "\n";
				temp_emb.push_back(temp);
			}
			embeddings.push_back(temp_emb);
			temp_emb.clear();
		}
	}
	knowledge_file.close();

	return {patterns, tokens, embeddings};
}

float DotProduct(std::vector<float> vect1, std::vector<float> vect2){
	float DotProduct = 0;
	for(int i = 0 ; i < vect1.size() ; i++){
		DotProduct += vect1[i] * vect2[i];
	}

	return DotProduct;
}

float CosineSim(std::vector<float> vect1, std::vector<float> vect2){
	float SumOfSquared1 = 0;
	for(const float& num : vect1){
		SumOfSquared1 += num*num;
	}
	float vect1_mag = std::sqrt(SumOfSquared1);

	float SumOfSquared2 = 0;
	for(const float& num : vect2){
		SumOfSquared2 += num*num;
	}
	float vect2_mag = std::sqrt(SumOfSquared2);

	float result = DotProduct(vect1, vect2)/(vect1_mag*vect2_mag);

	return result;
}
int main(){
	auto [patterns, tokens, embeddings] = parse();

	for(const auto& token : tokens){
		std::cout << token << " ";
	}
	std::cout << "\n";
	for(const auto& emb : embeddings){
		for(const auto& num : emb){
			std::cout << num << " ";
		}
		std::cout << "\n";
	}

	return 0;
}
