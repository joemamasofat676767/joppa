#include <vector>
#include <iterator>
#include <algorithm>
#include <lua.hpp>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>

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

extern "C" __attribute__((visibility("default"))){
	int parse(lua_State* L){
		GoodMap** UsrData = (GoodMap**)lua_newuserdata(L, sizeof(GoodMap*));
		*UsrData = new GoodMap();
	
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
			return 0;
		}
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
				(*UsrData)->add(std::move(knowledge_keys_temp), std::move(knowledge_values_temp));
			}
			knowledge_buckets_i += 2;
		}

		luaL_getmetatable(L, "GoodMap_m");
		lua_setmetatable(L, -2);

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

		//sperate lua able of token word and emb. num index by index
		lua_createtable(L, tokens.size(), 0);
		for(int i = 0; i < tokens.size(); i++){
			lua_createtable(L, 2, 0);
			lua_pushstring(L, tokens[i].c_str());
			lua_rawseti(L, -2, 1);
			lua_createtable(L, embeddings[i].size(), 0);
			std::cout << "emb" << i << ": ";
			for(const auto thing : embeddings[i]){
				std::cout << thing << " ";
			}
			std::cout << "\n";
			for(int j = 0 ; j < embeddings[i].size() ; j++){
				lua_pushnumber(L, embeddings[i][j]);
				lua_rawseti(L, -2, j + 1);
			}
			lua_rawseti(L, -2, 2);
			lua_rawseti(L, -2, i + 1);
		}

		return 2;
	}

	float c_math_DotProduct(std::vector<float> vect1, std::vector<float> vect2){
		float DotProduct = 0;
		for(int i = 0 ; i < vect1.size() ; i++){
			DotProduct += vect1[i] * vect2[i];
		}

		return DotProduct;
	}

	int math_CosineSim(lua_State* L){
		std::vector<float> vect1;
		std::vector<float> vect2;

		lua_pushnil(L);
		while(lua_next(L, 1) != 0){
			vect1.push_back(lua_tonumber(L, -1));
			lua_pop(L, 1);
		}
		lua_pushnil(L);
		while(lua_next(L, 2) != 0){
			vect2.push_back(lua_tonumber(L, -1));
			lua_pop(L, 1);
		}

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

		float result = c_math_DotProduct(vect1, vect2)/(vect1_mag*vect2_mag);

		lua_pushnumber(L, result);

		return 1;
	}

	int GoodMap_new(lua_State* L){
		GoodMap** UsrData = (GoodMap**)lua_newuserdata(L, sizeof(GoodMap*));
		*UsrData = new GoodMap();

		luaL_getmetatable(L, "GoodMap_m");
		lua_setmetatable(L, -2);

		return 1;
	}

	int GoodMap_gc(lua_State* L){
		GoodMap** UsrData = (GoodMap**)luaL_checkudata(L, 1, "GoodMap_m");
		if(*UsrData){
			delete *UsrData;
			*UsrData = nullptr;
		}

		return 0;
	}

	int GoodMap_add(lua_State* L){
		GoodMap** UsrData = (GoodMap**)luaL_checkudata(L, 1, "GoodMap_m");
		std::vector<uint16_t> key(lua_rawlen(L, 2));
		for(int i = 0; i < key.size(); lua_pop(L, 1)){
			lua_rawgeti(L, 2, i+1);
			key[i++] = (uint16_t)lua_tointeger(L, -1);
		}

		std::vector<uint16_t> value(lua_rawlen(L, 3));
		for(int i = 0; i < value.size(); lua_pop(L, 1)){
			lua_rawgeti(L, 3, i+1);
			value[i++] = (uint16_t)lua_tointeger(L, -1);
		}

		(*UsrData)->add(std::move(key), std::move(value));

		return 0;
	}

	int GoodMap_remove(lua_State* L){
		GoodMap** UsrData = (GoodMap**)luaL_checkudata(L, 1, "GoodMap_m");
		std::vector<uint16_t> key(lua_rawlen(L, 2));
		for(int i = 0; i < key.size(); lua_pop(L, 1)){
			lua_rawgeti(L, 2, i+1);
			key[i++] = (uint16_t)lua_tointeger(L, -1);
		}

		(*UsrData)->remove(key);

		return 0;
	}

	int GoodMap_get(lua_State* L){
		GoodMap** UsrData = (GoodMap**)luaL_checkudata(L, 1, "GoodMap_m");
		std::vector<uint16_t> key(lua_rawlen(L, 2));
		for(int i = 0; i < key.size(); lua_pop(L, 1)){
			lua_rawgeti(L, 2, i+1);
			key[i++] = (uint16_t)lua_tointeger(L, -1);
		}

		std::vector<uint16_t> value = (*UsrData)->get(key);

		lua_newtable(L);
		for(int i = 0; i < value.size(); i++){
			lua_pushinteger(L, value[i]);
			lua_rawseti(L, -2, i+1);
		}

		return 1;
	}

	int luaopen_modules(lua_State* L){
		const luaL_Reg GoodMap_methods[] = {
			{"GoodMap_add", GoodMap_add},
			{"GoodMap_remove", GoodMap_remove},
			{"GoodMap_get", GoodMap_get},
			{NULL, NULL}
		};
		luaL_newmetatable(L, "GoodMap_m");
		lua_pushvalue(L, -1);
		lua_setfield(L, -2, "__index");
		lua_pushcfunction(L, GoodMap_gc);
		lua_setfield(L, -2, "__gc");
		luaL_setfuncs(L, GoodMap_methods, 0);
		lua_pop(L, 1);
		lua_newtable(L);
		lua_pushcfunction(L, GoodMap_new);
		lua_setfield(L, -2, "GoodMap");
		lua_pushcfunction(L, parse);
		lua_setfield(L, -2, "parse");
		lua_pushcfunction(L, math_CosineSim);
		lua_setfield(L, -2, "math_CosineSim");

		return 1;
	}
}
